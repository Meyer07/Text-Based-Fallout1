#include "content.h"
#include "ui.h"

static int killian_present(Game *g) { return !player_flag(g, F_killian_dead); }
static int gizmo_present(Game *g) { return !player_flag(g, F_gizmo_dead); }

/* ------------------------------------------------------------------ combat hooks */

static void gizmo_casino_won(Game *g) {
  if (player_flag(g, F_gizmo_dead)) return;
  set_flag(g, F_gizmo_dead, 1);
  set_flag(g, F_gizmo_evidence, 1);
  advance_quest(g, Q_gizmo, 2);
  rep_add(g, REP_JUNKTOWN, 25);
  karma_add(g, 15);
  if (player_flag(g, F_trish_quest) && !player_flag(g, F_debt_paid)
      && !player_flag(g, F_debt_forgiven)) {
    set_flag(g, F_debt_forgiven, 1);
    advance_quest(g, Q_debt, 3);
    ui_event("info", "With Gizmo gone, nobody is left to collect Trish's debt.");
  }
  gain_xp(g, 250);
  ui_event("good", "Gizmo's office is quiet. The town outside has already noticed.");
}

static void dog_thugs_won(Game *g) {
  if (player_flag(g, F_dogmeat_joined)) return;
  set_flag(g, F_dogmeat_joined, 1);
  join_companion(g, 1, 40);
  gain_xp(g, 120);
  ui_event("good", "The dog licks its muzzle, looks at you once, and falls in beside you. "
                   "You decide to call it Dogmeat.");
}

static void skulz_won(Game *g) {
  if (player_flag(g, F_skulz_dead)) return;
  set_flag(g, F_skulz_dead, 1);
  gain_xp(g, 120);
  ui_event("good", "The Skulz are finished. Somebody in a window actually applauds.");
}

static void doc_won(Game *g) {
  if (player_flag(g, F_doc_morbid_dead)) return;
  set_flag(g, F_doc_morbid_dead, 1);
  advance_quest(g, Q_doc, 2);
  rep_add(g, REP_JUNKTOWN, 10);
  karma_add(g, 5);
  gain_xp(g, 150);
  ui_event("info", "The back room is worse than you imagined. You close the door.");
}

/* ------------------------------------------------------------------ actions */

static void fight_gizmo(Game *g) {
  const EnemyDef *group[] = { &E_GIZMO, &E_GANGSTER, &E_GANGSTER };
  combat_start(g, group, 3, 5, gizmo_casino_won);
}

static void steal_ledger(Game *g) {
  int chance = skill_value(&g->p, SK_STEAL) + 10;
  if (chance < 5) chance = 5;
  if (chance > 90) chance = 90;
  if (dice_roll(100) <= chance && add_item(g, I_LEDGER, 1)) {
    set_flag(g, F_gizmo_evidence, 1);
    advance_quest(g, Q_gizmo, 2);
    gain_xp(g, 100);
    ui_event("good", "You lift a leather ledger from Gizmo's desk and are out the back door "
                     "before the bouncer turns around.");
  } else {
    ui_event("bad", "A hand closes on your wrist. \"Gizmo wants a word.\"");
    const EnemyDef *group[] = { &E_GANGSTER, &E_GANGSTER };
    combat_start(g, group, 2, 4, NULL);
  }
}

static void fight_dog_thugs(Game *g) {
  const EnemyDef *group[] = { &E_THUG, &E_THUG };
  combat_start(g, group, 2, 4, dog_thugs_won);
}

static void fight_skulz(Game *g) {
  const EnemyDef *group[] = { &E_THUG, &E_THUG, &E_THUG };
  combat_start(g, group, 3, 6, skulz_won);
}

static void doc_heal(Game *g) {
  if (g->p.caps < 50) {
    ui_event("warn", "Doc Morbid looks at your caps, then at you. \"Fifty. Or bleed outside.\"");
    return;
  }
  g->p.caps -= 50;
  Derived d;
  derived_stats(&g->p, &d);
  g->p.hp = d.max_hp;
  g->p.crippled = 0;
  g->p.rads -= 50;
  if (g->p.rads < 0) g->p.rads = 0;
  ui_event("good", "Doc Morbid stitches, splints and doses you. It hurts exactly as much as "
                   "it should.");
}

static int doc_alive(Game *g) { return !player_flag(g, F_doc_morbid_dead); }
static int needs_cure(Game *g) { return doc_alive(g) && chem_addicted_count(g) > 0; }

static void cure_addiction(Game *g) {
  if (g->p.caps < 100) {
    ui_event("warn", "Doc Morbid looks at your caps. \"One hundred. Chems are not charity.\"");
    return;
  }
  g->p.caps -= 100;
  chem_cure_all(g);
}

static void confront_doc(Game *g) {
  const EnemyDef *group[] = { &E_DOC, &E_THUG };
  combat_start(g, group, 2, 4, doc_won);
}

static void shop_killian(Game *g) { shop_open(g, &SHOP_KILLIAN); }
static void shop_doc(Game *g) { shop_open(g, &SHOP_DOC); }

static int dog_here(Game *g) {
  return !player_flag(g, F_dogmeat_joined) && !player_flag(g, F_dogmeat_dead);
}

static int skulz_here(Game *g) { return !player_flag(g, F_skulz_dead); }
static int ledger_here(Game *g) {
  return !player_flag(g, F_gizmo_evidence) && !player_flag(g, F_gizmo_dead);
}
static int gizmo_here(Game *g) { return !player_flag(g, F_gizmo_dead); }
static int wreck_here(Game *g) {
  return player_flag(g, F_shipment_quest) && !player_flag(g, F_shipment_taken);
}

static void search_wreck(Game *g) {
  if (!add_item(g, I_MEDCRATE, 1)) {
    ui_event("warn", "You have no room for the crate.");
    return;
  }
  set_flag(g, F_shipment_taken, 1);
  advance_quest(g, Q_shipment, 2);
  gain_xp(g, 100);
  ui_event("loot", "The wrecked car's trunk is full of bandages and stimpaks, still in "
                   "Killian's crate. The Skulz were too busy drinking to fence it.");
}

static void gamble(Game *g) {
  if (g->p.caps < 50) {
    ui_event("warn", "You need 50 caps to sit at the table.");
    return;
  }
  g->p.caps -= 50;
  if (skill_check(&g->p, SK_GAMBLING, 15)) {
    g->p.caps += 100;
    ui_event("good", "You win the hand. The dealer's smile does not move.");
  } else {
    ui_event("bad", "You lose the hand. The dealer's smile does not move.");
  }
}

/* ------------------------------------------------------------------ Killian */

static const char *killian_start(Game *g) {
  if (player_flag(g, F_gizmo_exposed)) return "after";
  return "start";
}

static int has_ledger(Game *g) { return has_item(g, I_LEDGER); }
static int can_report_kill(Game *g) {
  return player_flag(g, F_gizmo_dead) && !player_flag(g, F_gizmo_exposed);
}

static int shipment_offer_available(Game *g) {
  return !player_flag(g, F_shipment_quest) && !player_flag(g, F_shipment_returned);
}
static int has_medcrate(Game *g) {
  return has_item(g, I_MEDCRATE) && !player_flag(g, F_shipment_returned);
}
static int doc_offer_available(Game *g) {
  return !player_flag(g, F_doc_quest) && !player_flag(g, F_doc_morbid_dead);
}
static int doc_reward_available(Game *g) {
  return player_flag(g, F_doc_quest) && player_flag(g, F_doc_morbid_dead)
         && !player_flag(g, F_doc_paid);
}
static int killian_favor_available(Game *g) {
  return !player_flag(g, F_favor_killian) && rep_at_least(g, REP_JUNKTOWN, 40);
}

static void expose_gizmo(Game *g) {
  /* Reached only from the two Killian turn-ins, which hide themselves once done. */
  set_flag(g, F_gizmo_exposed, 1);
  rep_add(g, REP_JUNKTOWN, 20);
  karma_add(g, 10);
}

static void reward_shipment(Game *g) { rep_add(g, REP_JUNKTOWN, 10); }
static void reward_doc_room(Game *g) {
  rep_add(g, REP_JUNKTOWN, 10);
  karma_add(g, 5);
}

static const DialogOption killian_options[] = {
  { .label = "What is the trouble in this town?", .next = "gizmo" },
  { .label = "I have Gizmo's ledger.", .next = "evidence", .avail = has_ledger,
    .take_item = ITEM_TAKE(I_LEDGER), .set_flag = FLAG_SET(F_gizmo_dead),
    .advance_quest = QUEST_SET(Q_gizmo), .stage = 3, .caps = 300, .xp = 250,
    .extra = expose_gizmo },
  { .label = "Gizmo is dead.", .next = "dead", .avail = can_report_kill,
    .set_flag = FLAG_SET(F_gizmo_exposed),
    .advance_quest = QUEST_SET(Q_gizmo), .stage = 3, .caps = 300, .xp = 250,
    .extra = expose_gizmo },
  { .label = "A crate of yours went missing.", .next = "shipment",
    .avail = shipment_offer_available },
  { .label = "I found your shipment.", .next = "shipment_return", .avail = has_medcrate,
    .take_item = ITEM_TAKE(I_MEDCRATE), .set_flag = FLAG_SET(F_shipment_returned),
    .advance_quest = QUEST_SET(Q_shipment), .stage = 3, .caps = 200, .xp = 200,
    .extra = reward_shipment },
  { .label = "Doc Morbid's back room.", .next = "doc_room", .avail = doc_offer_available },
  { .label = "Doc Morbid is dead.", .next = "doc_return", .avail = doc_reward_available,
    .set_flag = FLAG_SET(F_doc_paid), .advance_quest = QUEST_SET(Q_doc), .stage = 3,
    .caps = 150, .xp = 150, .extra = reward_doc_room },
  { .label = "You look like you could use a hand.", .next = "favor",
    .avail = killian_favor_available, .set_flag = FLAG_SET(F_favor_killian),
    .give_item = ITEM_GIVE(I_STIMPAK), .give_qty = 3, .caps = 50, .xp = 100 },
  { .label = "Just looking around.", .next = NULL },
};

static const DialogNode killian_nodes[] = {
  {
    .id = "start",
    .text = "Killian Darkwater keeps his hands where customers can see them and his shotgun "
            "where they cannot. \"Sheriff, shopkeeper, and the closest thing this town has to "
            "a court. What do you need?\"",
    .options = killian_options, .noptions = COUNT(killian_options),
  },
  {
    .id = "gizmo",
    .flag_on_enter = FLAG_SET(F_killian_met),
    .quest_on_enter = QUEST_SET(Q_gizmo), .stage_on_enter = 1,
    .text = "\"Gizmo. Fat man, casino at the end of the street, runs the Skulz and half the "
            "crime between here and the Hub. I cannot touch him without proof. Get me "
            "something a court would accept, or get him dead and I will call it justice.\"",
    .options = killian_options, .noptions = COUNT(killian_options),
  },
  {
    .id = "evidence",
    .text = "Killian reads the ledger for a long time. \"This is enough. I will take four "
            "deputies and close the casino tonight. You should be somewhere else when it "
            "happens.\"",
    .options = killian_options, .noptions = COUNT(killian_options),
  },
  {
    .id = "dead",
    .text = "\"Then the town is mine to keep clean. Or as clean as it gets.\" He counts out "
            "caps without being asked.",
    .options = killian_options, .noptions = COUNT(killian_options),
  },
  {
    .id = "shipment",
    .flag_on_enter = FLAG_SET(F_shipment_quest),
    .quest_on_enter = QUEST_SET(Q_shipment), .stage_on_enter = 1,
    .text = "\"A crate of medical supplies. Stimpaks, antiseptic, bandages. It was on the "
            "north road with a caravan that came back lighter than it left. The Skulz drink "
            "in the alley behind Gizmo's. Find the crate and I will make it worth your time.\"",
    .options = killian_options, .noptions = COUNT(killian_options),
  },
  {
    .id = "shipment_return",
    .text = "Killian opens the crate, checks the seals, and lets out a breath he has been "
            "holding for a week. \"Two hundred caps. And the clinic stays open.\"",
    .options = killian_options, .noptions = COUNT(killian_options),
  },
  {
    .id = "doc_room",
    .flag_on_enter = FLAG_SET(F_doc_quest),
    .quest_on_enter = QUEST_SET(Q_doc), .stage_on_enter = 1,
    .text = "\"People go into Doc Morbid's back room and do not come out. I have no proof, "
            "and he has friends. If you find something a court would accept, there is a "
            "hundred and fifty caps in it for you.\"",
    .options = killian_options, .noptions = COUNT(killian_options),
  },
  {
    .id = "doc_return",
    .text = "\"I heard. The whole street heard.\" Killian counts out the caps and does not "
            "look happy about any of it. \"Junktown owes you one. Try not to collect it all "
            "at once.\"",
    .options = killian_options, .noptions = COUNT(killian_options),
  },
  {
    .id = "favor",
    .text = "Killian sets three stimpaks on the counter and adds a handful of caps without "
            "counting them. \"I have watched you work. Junktown does not have many people "
            "who finish what they start. Take these. Call it an investment.\"",
    .options = killian_options, .noptions = COUNT(killian_options),
  },
  {
    .id = "after",
    .text = "\"The casino is closed. The Skulz are finished. If you ever want a badge, come "
            "back and ask.\"",
    .end = 1,
  },
};

static const Npc killian = {
  .id = "killian", .name = "Killian Darkwater", .start = killian_start,
  .nodes = killian_nodes, .nnodes = COUNT(killian_nodes), .present = killian_present,
};

/* ------------------------------------------------------------------ Trish's debt */

static int debt_solved(Game *g) {
  return player_flag(g, F_debt_paid) || player_flag(g, F_debt_forgiven)
         || player_flag(g, F_gizmo_dead);
}
static int debt_pay_available(Game *g) {
  return !debt_solved(g) && g->p.caps >= 100;
}
static int debt_talk_available(Game *g) {
  return !debt_solved(g) && !player_flag(g, F_trish_quest);
}
static int debt_forgive_available(Game *g) {
  return player_flag(g, F_trish_quest) && !debt_solved(g);
}

static void forgive_debt(Game *g) {
  if (skill_check(&g->p, SK_SPEECH, -10)) {
    set_flag(g, F_debt_forgiven, 1);
    advance_quest(g, Q_debt, 3);
    gain_xp(g, 200);
    ui_event("good", "Gizmo looks at you for a long moment, then laughs without humour. "
                     "\"Fine. The farmer is a rounding error. Get out of my casino.\"");
  } else {
    ui_event("bad", "Gizmo's smile does not move. \"The debt stands. Tell the girl to "
                    "find a hundred caps, or a new brother.\"");
  }
}

static const char *trish_after(Game *g) {
  if (player_flag(g, F_gizmo_dead))
    return "\"They say Gizmo is dead. I keep waiting for someone to come and tell me it is a "
           "trick. Thank you.\"";
  if (player_flag(g, F_debt_paid))
    return "\"I paid him. Every cap I had. My brother can walk again, and that is enough.\"";
  return "\"You talked him down. I did not think anyone could. I owe you, wastelander.\"";
}

static const char *trish_start(Game *g) {
  return debt_solved(g) ? "after" : "start";
}

static const DialogOption trish_options[] = {
  { .label = "Here. One hundred caps.", .next = "paid", .avail = debt_pay_available,
    .caps = -100, .xp = 150, .set_flag = FLAG_SET(F_debt_paid),
    .advance_quest = QUEST_SET(Q_debt), .stage = 3 },
  { .label = "I will talk to Gizmo.", .next = "talk", .avail = debt_talk_available },
  { .label = "Not my problem.", .next = NULL },
};

static const DialogNode trish_nodes[] = {
  {
    .id = "start",
    .text = "A woman in a patched coat is sitting on a crate in the alley, holding a length of "
            "pipe like it might grow into a weapon. \"You are not one of Gizmo's men. My "
            "brother owes him a hundred caps. They are going to break his hands tomorrow.\"",
    .options = trish_options, .noptions = COUNT(trish_options),
  },
  {
    .id = "talk",
    .flag_on_enter = FLAG_SET(F_trish_quest),
    .quest_on_enter = QUEST_SET(Q_debt), .stage_on_enter = 1,
    .text = "\"His name is Alec. He is seventeen and he is stupid, and he is the only family I "
            "have. Gizmo listens to money and to fear. I do not know which one you are.\"",
    .options = trish_options, .noptions = COUNT(trish_options),
  },
  {
    .id = "paid",
    .text = "She counts the caps twice, then puts them in her coat like they might evaporate. "
            "\"I will not forget this. Neither will Alec, when he stops being an idiot.\"",
    .end = 1,
  },
  {
    .id = "after",
    .dyn = trish_after,
    .end = 1,
  },
};

static const Npc trish = {
  .id = "trish", .name = "Trish", .start = trish_start,
  .nodes = trish_nodes, .nnodes = COUNT(trish_nodes),
};

/* ------------------------------------------------------------------ Gizmo */

static const DialogOption gizmo_options[] = {
  { .label = "You are a criminal.", .next = "threat" },
  { .label = "What do you want?", .next = "business" },
  { .label = "Forget the farmer's debt. (Speech)", .next = NULL,
    .avail = debt_forgive_available, .extra = forgive_debt },
  { .label = "Never mind.", .next = NULL },
};

static const DialogOption gizmo_threat_options[] = {
  { .label = "This ends now.", .next = NULL, .extra = fight_gizmo },
  { .label = "I will be back.", .next = NULL },
};

static const DialogNode gizmo_nodes[] = {
  {
    .id = "start",
    .text = "Gizmo fills a chair like a sack of grain fills a wheelbarrow. \"A new face. "
            "Looking for work, or looking for trouble? Both pay, in different ways.\"",
    .options = gizmo_options, .noptions = COUNT(gizmo_options),
  },
  {
    .id = "business",
    .text = "\"I want Killian to stop pretending he runs this town. Bring me his badge, or "
            "just bring me the news that he is dead. Either way, there is a hundred caps in "
            "it for you.\"",
    .options = gizmo_options, .noptions = COUNT(gizmo_options),
  },
  {
    .id = "threat",
    .text = "\"You walk in here with accusations and no gun in your hand? I like the nerve. "
            "I do not like the mouth.\"",
    .options = gizmo_threat_options, .noptions = COUNT(gizmo_threat_options),
  },
};

static const Npc gizmo = {
  .id = "gizmo", .name = "Gizmo", .nodes = gizmo_nodes, .nnodes = COUNT(gizmo_nodes),
  .present = gizmo_present,
};

/* ------------------------------------------------------------------ Doc Morbid */

static const DialogNode doc_nodes[] = {
  {
    .id = "start",
    .text = "The doctor is washing his hands in water that has been used at least once "
            "already. \"Injured, or shopping? I do not do both at the same price.\"",
    .end = 1,
  },
};

static const Npc doc = {
  .id = "doc", .name = "Doc Morbid", .nodes = doc_nodes, .nnodes = COUNT(doc_nodes),
  .present = doc_alive,
};

/* ------------------------------------------------------------------ areas */

static const Exit exits_gate[] = { { "Into Junktown", "north", "street" } };

static const Exit exits_street[] = {
  { "Killian's store", "west", "killian" },
  { "Gizmo's casino", "east", "casino" },
  { "Doc Morbid's", "north", "doc" },
  { "The alley", "south", "alley" },
  { "Back to the gate", "south", "gate" },
};
static const Action actions_street[] = {
  { "Deal with the Skulz", skulz_here, fight_skulz },
};

static const Exit exits_killian[] = { { "Back to the street", "east", "street" } };
static const char *const npcs_killian[] = { "killian" };
static const Action actions_killian[] = {
  { "Browse the shelves", NULL, shop_killian },
};

static const Exit exits_casino[] = { { "Back to the street", "west", "street" } };
static const char *const npcs_casino[] = { "gizmo" };
static const Action actions_casino[] = {
  { "Gamble 50 caps", NULL, gamble },
  { "Lift Gizmo's ledger", ledger_here, steal_ledger },
  { "Confront Gizmo", gizmo_here, fight_gizmo },
};

static const Exit exits_doc[] = { { "Back to the street", "south", "street" } };
static const char *const npcs_doc[] = { "doc" };
static const Action actions_doc[] = {
  { "Get patched up (50 caps)", doc_alive, doc_heal },
  { "Treat chem addiction (100 caps)", needs_cure, cure_addiction },
  { "Browse medical supplies", doc_alive, shop_doc },
  { "Ask about the back room", doc_alive, confront_doc },
};

static const Exit exits_alley[] = { { "Back to the street", "north", "street" } };
static const char *const npcs_alley[] = { "trish" };
static const Action actions_alley[] = {
  { "Intervene - two thugs are kicking a dog", dog_here, fight_dog_thugs },
  { "Search the wrecked car", wreck_here, search_wreck },
};

static const Area junktown_areas[] = {
  {
    .id = "gate", .name = "Junktown Gate",
    .desc = "A gate made of car doors and chain-link, watched by a man with a hunting rifle "
            "and no visible sense of humour. On the other side, a street of lean-tos and "
            "neon that still works.",
    .exits = exits_gate, .nexits = COUNT(exits_gate),
    .worldmap = 1,
  },
  {
    .id = "street", .name = "Main Street",
    .desc = "Junktown is built out of whatever the war left lying around: sheet metal, "
            "billboard faces, a traffic light wired to a generator. A dog is barking "
            "somewhere behind the buildings.",
    .exits = exits_street, .nexits = COUNT(exits_street),
    .actions = actions_street, .nactions = COUNT(actions_street),
  },
  {
    .id = "killian", .name = "Killian's Store",
    .desc = "Shelves of canned food, ammunition, and tools arranged with a shopkeeper's "
            "obsessive care. A star badge is nailed above the register.",
    .exits = exits_killian, .nexits = COUNT(exits_killian),
    .npcs = npcs_killian, .nnpcs = COUNT(npcs_killian),
    .actions = actions_killian, .nactions = COUNT(actions_killian),
  },
  {
    .id = "casino", .name = "Gizmo's Casino",
    .desc = "Carpet that was red in another century, a bar, three card tables, and men whose "
            "suits fit badly over their guns. Gizmo's office door is behind the bar.",
    .exits = exits_casino, .nexits = COUNT(exits_casino),
    .npcs = npcs_casino, .nnpcs = COUNT(npcs_casino),
    .actions = actions_casino, .nactions = COUNT(actions_casino),
  },
  {
    .id = "doc", .name = "Doc Morbid's",
    .desc = "An operating table, a cabinet of labelled bottles, and a back room with a door "
            "that does not quite close. The doctor smiles at you with all four of his teeth.",
    .exits = exits_doc, .nexits = COUNT(exits_doc),
    .npcs = npcs_doc, .nnpcs = COUNT(npcs_doc),
    .actions = actions_doc, .nactions = COUNT(actions_doc),
  },
  {
    .id = "alley", .name = "The Alley",
    .desc = "A dead-end between two buildings. Broken bottles, a burnt-out car, and a dog "
            "with its ribs showing, backed against the wall while two men take turns.",
    .exits = exits_alley, .nexits = COUNT(exits_alley),
    .npcs = npcs_alley, .nnpcs = COUNT(npcs_alley),
    .actions = actions_alley, .nactions = COUNT(actions_alley),
  },
};

static const Npc *const junktown_npcs[] = { &killian, &gizmo, &doc, &trish };

const Location loc_junktown = {
  .id = "junktown", .name = "Junktown", .travel_days = 2, .danger = 2,
  .entry = "gate",
  .intro = "A town with one sheriff, one casino, and a great deal of unfinished business.",
  .areas = junktown_areas, .nareas = COUNT(junktown_areas),
  .npcs = junktown_npcs, .nnpcs = COUNT(junktown_npcs),
};
