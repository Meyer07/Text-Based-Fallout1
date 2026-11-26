#include "content.h"
#include "ui.h"

static int can_negotiate(Game *g) { return skill_value(&g->p, SK_SPEECH) >= 65; }

static void regulators_won(Game *g) {
  if (player_flag(g, F_regulators_dead)) return;
  set_flag(g, F_regulators_dead, 1);
  set_flag(g, F_blades_allied, 1);
  advance_quest(g, Q_blades, 2);
  rep_add(g, REP_ADYTUM, 30);
  karma_add(g, 10);
  gain_xp(g, 350);
  ui_event("good", "The Regulators' headquarters is quiet. In Adytum, the Blades come out of "
                   "hiding one street at a time.");
}

static void fight_regulators(Game *g) {
  const EnemyDef *group[] = { &E_REGULATOR, &E_REGULATOR, &E_REGULATOR };
  combat_start(g, group, 3, 6, regulators_won);
}

static void peace_deal(Game *g) {
  if (player_flag(g, F_blades_allied)) return;
  set_flag(g, F_blades_allied, 1);
  set_flag(g, F_regulators_allied, 1);
  advance_quest(g, Q_blades, 2);
  rep_add(g, REP_ADYTUM, 40);
  karma_add(g, 25);
  gain_xp(g, 300);
  ui_event("good", "It takes an hour of shouting and one table slammed hard enough to break, "
                   "but the Blades and the Regulators agree to divide Adytum instead of "
                   "burying it.");
}

static int blades_open(Game *g) {
  return !player_flag(g, F_blades_allied) && !player_flag(g, F_regulators_dead);
}

static void shop_gunrunners(Game *g) { shop_open(g, &SHOP_GUNRUNNERS); }

static void learn_master(Game *g) {
  if (player_flag(g, F_master_known)) return;
  set_flag(g, F_master_known, 1);
  set_flag(g, F_cathedral_known, 1);
  g->discovered[find_location("cathedral")] = 1;
  advance_quest(g, Q_master, 1);
  rep_add(g, REP_FOLLOWERS, 15);
  gain_xp(g, 250);
  ui_event("info", "The Followers copy the relevant pages for you. The Cathedral is on your "
                   "map.");
}

/* ------------------------------------------------------------------ Razor */

static int scout_offer_available(Game *g) {
  return !player_flag(g, F_scout_quest) && !player_flag(g, F_scout_returned)
         && !has_item(g, I_SCOUTTAGS);
}
static int scout_tags_ready(Game *g) {
  return has_item(g, I_SCOUTTAGS) && !player_flag(g, F_scout_returned);
}

static void razor_scout_reward(Game *g) {
  rep_add(g, REP_ADYTUM, 20);
  karma_add(g, 10);
}

static const char *razor_start(Game *g) {
  if (player_flag(g, F_blades_allied)) return "peace";
  if (player_flag(g, F_regulators_dead)) return "victory";
  return "start";
}

static const DialogOption razor_peace_options[] = {
  { .label = "Go talk to them.", .next = NULL, .extra = peace_deal },
  { .label = "On second thought, fight.", .next = NULL, .extra = fight_regulators },
};

static int razor_favor_available(Game *g) {
  return !player_flag(g, F_favor_razor) && rep_at_least(g, REP_ADYTUM, 40);
}

static const DialogOption razor_options[] = {
  { .label = "What is the situation in Adytum?", .next = "situation" },
  { .label = "I will deal with the Regulators.", .next = "accept",
    .extra = fight_regulators },
  { .label = "There has to be another way. (Speech)", .next = "peace_talk",
    .avail = can_negotiate },
  { .label = "One of your people never came back.", .next = "scout_offer",
    .avail = scout_offer_available },
  { .label = "I found your scout in the old subway.", .next = "scout_done",
    .avail = scout_tags_ready, .take_item = ITEM_TAKE(I_SCOUTTAGS),
    .set_flag = FLAG_SET(F_scout_returned), .advance_quest = QUEST_SET(Q_scout),
    .stage = 3, .caps = 250, .xp = 250, .extra = razor_scout_reward },
  { .label = "The Blades seem to trust me now.", .next = "favor",
    .avail = razor_favor_available, .set_flag = FLAG_SET(F_favor_razor),
    .caps = 150, .xp = 100 },
  { .label = "Not now.", .next = NULL },
};

static const DialogNode razor_nodes[] = {
  {
    .id = "start",
    .text = "Razor keeps her back to a wall and her hand near a knife. \"The Blades. We were "
            "here before the Regulators decided they owned the place. Now they take our food, "
            "our guns, and anybody who argues.\"",
    .options = razor_options, .noptions = COUNT(razor_options),
  },
  {
    .id = "situation",
    .quest_on_enter = QUEST_SET(Q_blades), .stage_on_enter = 1,
    .text = "\"Their headquarters is the old bank on the north side. Twelve of them, maybe "
            "more. If you clear it, Adytum is ours. If you talk them down, it is everybody's. "
            "I am not optimistic about the second one.\"",
    .options = razor_options, .noptions = COUNT(razor_options),
  },
  {
    .id = "accept",
    .flag_on_enter = FLAG_SET(F_blades_allied),
    .text = "\"Then we fight. Try to leave the building standing; we need the roof.\"",
    .end = 1,
  },
  {
    .id = "peace_talk",
    .text = "\"You want to negotiate with men who hang people from lampposts? Fine. Talk. If "
            "it works I will owe you something I do not know how to pay.\"",
    .options = razor_peace_options, .noptions = COUNT(razor_peace_options),
  },
  {
    .id = "peace",
    .text = "\"They stayed. We stayed. Nobody hung anybody this week. In Adytum that counts "
            "as a golden age.\"",
    .end = 1,
  },
  {
    .id = "victory",
    .text = "\"The Regulators are gone. The market opened this morning and nobody charged a "
            "toll. You should come back in a year and see what we build.\"",
    .end = 1,
  },
  {
    .id = "scout_offer",
    .flag_on_enter = FLAG_SET(F_scout_quest),
    .quest_on_enter = QUEST_SET(Q_scout), .stage_on_enter = 1,
    .text = "Razor stares at the chalk map for a moment before answering. \"Tomas. He went "
            "down into the old subway three days ago to check the water line. The Regulators "
            "will not go below ground, and I cannot spare the people who would. Bring me his "
            "tags. Or bring me him, and I will pretend I did not cry.\"",
    .options = razor_options, .noptions = COUNT(razor_options),
  },
  {
    .id = "scout_done",
    .text = "Razor turns the tags over twice, reading the stamp. \"Tomas. He was nineteen and "
            "he could not swim.\" She puts them in her coat very carefully and counts out caps "
            "without looking at you.\"We bury our own. Now we can.\"",
    .end = 1,
  },
  {
    .id = "favor",
    .text = "Razor does not thank you. She reaches under the map table and puts a roll of caps "
            "in your hand. \"The Blades pay their debts. It is the only thing we own outright. "
            "Do not spend it all on chems.\"",
    .options = razor_options, .noptions = COUNT(razor_options),
  },
};

static const Npc razor = {
  .id = "razor", .name = "Razor", .start = razor_start, .nodes = razor_nodes,
  .nnodes = COUNT(razor_nodes),
};

/* ------------------------------------------------------------------ Nicole */

static int jules_offer_available(Game *g) {
  return !player_flag(g, F_follower_quest) && !player_flag(g, F_jules_found)
         && !player_flag(g, F_follower_returned);
}
static int jules_return_available(Game *g) {
  return player_flag(g, F_jules_found) && !player_flag(g, F_follower_returned);
}

static void jules_reward(Game *g) {
  rep_add(g, REP_FOLLOWERS, 25);
  karma_add(g, 15);
}

static int nicole_favor_available(Game *g) {
  return !player_flag(g, F_favor_nicole) && rep_at_least(g, REP_FOLLOWERS, 40);
}

static const DialogOption nicole_options[] = {
  { .label = "What is the Cathedral?", .next = "cathedral" },
  { .label = "Who is the Master?", .next = "master" },
  { .label = "Has anyone from the library gone missing?", .next = "follower_offer",
    .avail = jules_offer_available },
  { .label = "Jules is out of the Cathedral.", .next = "jules_done",
    .avail = jules_return_available, .set_flag = FLAG_SET(F_follower_returned),
    .advance_quest = QUEST_SET(Q_follower), .stage = 3, .caps = 200, .xp = 250,
    .extra = jules_reward },
  { .label = "Your people have been good to me.", .next = "favor",
    .avail = nicole_favor_available, .set_flag = FLAG_SET(F_favor_nicole),
    .give_item = ITEM_GIVE(I_RADAWAY), .give_qty = 2, .xp = 100 },
  { .label = "I will come back.", .next = NULL },
};

static const DialogNode nicole_nodes[] = {
  {
    .id = "start",
    .text = "The Followers' library is shelves of salvaged books and one working terminal. "
            "Nicole looks up from a page she has clearly read before. \"You are looking for "
            "something. Most people who come here are.\"",
    .options = nicole_options, .noptions = COUNT(nicole_options),
  },
  {
    .id = "cathedral",
    .text = "\"A cult, east of the Boneyard. They take in anyone with nowhere to go, and a few "
            "of them do not come back out. There is a vault underneath. We have known for "
            "years and done nothing, because knowing is easier.\"",
    .options = nicole_options, .noptions = COUNT(nicole_options),
  },
  {
    .id = "master",
    .text = "\"A pre-war scientist, or what is left of one. He was at Mariposa when the FEV "
            "leaked. Now he wears a robe and calls himself the Master, and he believes he is "
            "saving the human race by replacing it.\"",
    .options = nicole_options, .noptions = COUNT(nicole_options),
  },
  {
    .id = "learned",
    .text = "\"I have copied the references for you. The Cathedral, the route east, the old "
            "military base. Whatever you do with them, do not do nothing.\"",
    .end = 1,
  },
  {
    .id = "follower_offer",
    .flag_on_enter = FLAG_SET(F_follower_quest),
    .quest_on_enter = QUEST_SET(Q_follower), .stage_on_enter = 1,
    .text = "Nicole closes the book she is reading, which she has not done for anyone else. "
            "\"Jules. He went to the Cathedral three weeks ago to write about the services and "
            "he stopped writing on the second day. I have nobody to send who would not be "
            "swallowed whole. Bring him back, or bring me the truth.\"",
    .options = nicole_options, .noptions = COUNT(nicole_options),
  },
  {
    .id = "jules_done",
    .text = "Nicole listens to the whole story without interrupting. \"He was always better "
            "with books than with people.\" She counts out caps from a drawer that is mostly "
            "paperclips. \"Take these. And if you go back to that Cathedral, do not go alone.\"",
    .end = 1,
  },
  {
    .id = "favor",
    .text = "Nicole slides two packs of RadAway across the desk. \"You have done more for the "
            "Followers than most of our readers. Take these. The library will still be here "
            "when you get back. I hope.\"",
    .options = nicole_options, .noptions = COUNT(nicole_options),
  },
};

static const Npc nicole = {
  .id = "nicole", .name = "Nicole", .nodes = nicole_nodes, .nnodes = COUNT(nicole_nodes),
};

/* ------------------------------------------------------------------ Rook */

static int prototype_offer_available(Game *g) {
  return !player_flag(g, F_guns_quest) && !player_flag(g, F_prototype_returned)
         && !has_item(g, I_PROTORECEIVER);
}
static int prototype_ready(Game *g) {
  return has_item(g, I_PROTORECEIVER) && !player_flag(g, F_prototype_returned);
}

static void prototype_reward(Game *g) {
  rep_add(g, REP_GUNRUNNERS, 25);
  if (add_item(g, I_PROTORIFLE, 1)) {
    ui_event("loot", "Rook pushes a rebuilt laser rifle across the bench. \"Field test it. "
                     "Bring it back in one piece and we will talk about a discount.\"");
  } else if (g->ndropped < MAX_DROPPED) {
    g->dropped[g->ndropped].loc = g->loc;
    g->dropped[g->ndropped].area = g->area;
    g->dropped[g->ndropped].item = I_PROTORIFLE;
    g->ndropped++;
    ui_event("info", "You have no room, so Rook leaves the prototype rifle on the counter.");
  } else {
    ui_event("warn", "You have no room for the prototype rifle.");
  }
}

static int rook_favor_available(Game *g) {
  return !player_flag(g, F_favor_rook) && rep_at_least(g, REP_GUNRUNNERS, 40);
}

static const DialogOption rook_options[] = {
  { .label = "What happened to your test range?", .next = "range_offer",
    .avail = prototype_offer_available },
  { .label = "I brought the prototype receiver back.", .next = "range_done",
    .avail = prototype_ready, .take_item = ITEM_TAKE(I_PROTORECEIVER),
    .set_flag = FLAG_SET(F_prototype_returned), .advance_quest = QUEST_SET(Q_guns),
    .stage = 3, .caps = 400, .xp = 300, .extra = prototype_reward },
  { .label = "The foreman says I am good for it.", .next = "favor",
    .avail = rook_favor_available, .set_flag = FLAG_SET(F_favor_rook),
    .give_item = ITEM_GIVE(I_AMMO762), .give_qty = 30, .xp = 100 },
  { .label = "Show me what you sell.", .next = NULL, .extra = shop_gunrunners },
  { .label = "Goodbye.", .next = NULL },
};

static const DialogNode rook_nodes[] = {
  {
    .id = "start",
    .text = "Rook runs the Gun Runners' bench with a file in one hand and a cigarette in the "
            "other. \"You are not here to buy, or you would be looking at the rack. Speak.\"",
    .options = rook_options, .noptions = COUNT(rook_options),
  },
  {
    .id = "range_offer",
    .flag_on_enter = FLAG_SET(F_guns_quest),
    .quest_on_enter = QUEST_SET(Q_guns), .stage_on_enter = 1,
    .text = "\"Radscorpions moved into the old test range east of here and we lost a prototype "
            "receiver in the shed. Pre-war emitter, hand-wound, irreplaceable. Kill the "
            "scorpions, bring the receiver back, and I will make it worth your ammunition.\"",
    .options = rook_options, .noptions = COUNT(rook_options),
  },
  {
    .id = "range_done",
    .text = "Rook turns the receiver over, checks the winding, and allows himself one "
            "satisfied grunt. \"Four hundred caps. And do not tell the foreman I gave you the "
            "rifle.\"",
    .end = 1,
  },
  {
    .id = "favor",
    .text = "Rook nudges a box of rifle rounds across the bench with one finger. \"Friends of "
            "the shop get the employee rate. Do not tell the foreman. Do not tell anyone, "
            "really.\"",
    .options = rook_options, .noptions = COUNT(rook_options),
  },
};

static const Npc rook = {
  .id = "rook", .name = "Rook", .nodes = rook_nodes, .nnodes = COUNT(rook_nodes),
};

/* ------------------------------------------------------------------ later-area quests */

static int ghouls_here(Game *g) { return !player_flag(g, F_subway_cleared); }
static int scout_body_here(Game *g) {
  return player_flag(g, F_subway_cleared) && !player_flag(g, F_scout_tags_taken);
}

static void subway_won(Game *g) {
  if (player_flag(g, F_subway_cleared)) return;
  set_flag(g, F_subway_cleared, 1);
  gain_xp(g, 120);
  ui_event("good", "The last ghoul stops moving. The platform beyond is empty except for a "
                   "body in a Blades jacket.");
}

static void fight_subway(Game *g) {
  const EnemyDef *group[] = { &E_GHOUL, &E_GHOUL, &E_RADSCORPION };
  combat_start(g, group, 3, 5, subway_won);
}

static void take_scout_tags(Game *g) {
  if (!add_item(g, I_SCOUTTAGS, 1)) {
    ui_event("warn", "You have no room for the tags.");
    return;
  }
  set_flag(g, F_scout_tags_taken, 1);
  advance_quest(g, Q_scout, 2);
  gain_xp(g, 100);
  ui_event("loot", "Tomas is against the far wall with his knife still in his hand. You take "
                   "the tags and leave him the knife.");
}

static int scorpions_here(Game *g) { return !player_flag(g, F_range_cleared); }
static int shed_searchable(Game *g) {
  return player_flag(g, F_range_cleared) && !player_flag(g, F_prototype_taken);
}

static void range_won(Game *g) {
  if (player_flag(g, F_range_cleared)) return;
  set_flag(g, F_range_cleared, 1);
  gain_xp(g, 150);
  ui_event("good", "The range goes quiet. Brass casings crunch under your boots all the way "
                   "to the shed.");
}

static void fight_range(Game *g) {
  const EnemyDef *group[] = { &E_RADSCORPION, &E_RADSCORPION };
  combat_start(g, group, 2, 7, range_won);
}

static void take_prototype(Game *g) {
  if (!add_item(g, I_PROTORECEIVER, 1)) {
    ui_event("warn", "You have no room for the receiver.");
    return;
  }
  set_flag(g, F_prototype_taken, 1);
  advance_quest(g, Q_guns, 2);
  gain_xp(g, 150);
  ui_event("loot", "The testing shed is half collapsed. Under a bench, in a foam case that "
                   "has outlived the country that made it: the prototype receiver.");
}

/* ------------------------------------------------------------------ areas */

static const Exit exits_gate[] = { { "Into Adytum", "north", "adytum" } };

static const Exit exits_adytum[] = {
  { "The Blades' camp", "west", "blades" },
  { "Regulator headquarters", "north", "regulators" },
  { "Gun Runners", "east", "gunrunners" },
  { "The Followers' library", "south", "library" },
  { "The old subway", "down", "subway" },
  { "Back to the gate", "out", "gate" },
};

static const Exit exits_blades[] = { { "Back to Adytum", "east", "adytum" } };
static const char *const npcs_blades[] = { "razor" };
static const Action actions_blades[] = {
  { "March on the Regulators", blades_open, fight_regulators },
};

static const Exit exits_regulators[] = { { "Back to Adytum", "south", "adytum" } };
static const Action actions_regulators[] = {
  { "Attack the Regulators", blades_open, fight_regulators },
};

static const Exit exits_gunrunners[] = {
  { "The old test range", "east", "range" },
  { "Back to Adytum", "west", "adytum" },
};
static const char *const npcs_gunrunners[] = { "rook" };
static const Action actions_gunrunners[] = {
  { "Browse the Gun Runners' stock", NULL, shop_gunrunners },
};

static const Exit exits_subway[] = { { "Back up to Adytum", "up", "adytum" } };
static const Action actions_subway[] = {
  { "Fight the feral ghouls", ghouls_here, fight_subway },
  { "Take the scout's tags", scout_body_here, take_scout_tags },
};

static const Exit exits_range[] = { { "Back to the Gun Runners", "west", "gunrunners" } };
static const Action actions_range[] = {
  { "Fight the radscorpions", scorpions_here, fight_range },
  { "Search the testing shed", shed_searchable, take_prototype },
};

static const Exit exits_library[] = { { "Back to Adytum", "north", "adytum" } };
static const char *const npcs_library[] = { "nicole" };
static const Action actions_library[] = {
  { "Ask Nicole about the Master", NULL, learn_master },
};

static const Area boneyard_areas[] = {
  {
    .id = "gate", .name = "Boneyard Gate",
    .desc = "Ruined suburbs, stripped cars, and a wall built from the rubble of a freeway. "
            "Beyond it, the settlement of Adytum, and the Gun Runners' factory smoke.",
    .exits = exits_gate, .nexits = COUNT(exits_gate),
    .worldmap = 1,
  },
  {
    .id = "adytum", .name = "Adytum",
    .desc = "Clean streets, for the Boneyard. A market, a church with a new roof, and "
            "Regulators on the corner with rifles and no smiles.",
    .exits = exits_adytum, .nexits = COUNT(exits_adytum),
  },
  {
    .id = "blades", .name = "Blades' Camp",
    .desc = "A basement under a collapsed library, full of bedrolls and knives. Razor stands "
            "over a map drawn on the floor in chalk.",
    .exits = exits_blades, .nexits = COUNT(exits_blades),
    .npcs = npcs_blades, .nnpcs = COUNT(npcs_blades),
    .actions = actions_blades, .nactions = COUNT(actions_blades),
  },
  {
    .id = "regulators", .name = "Regulator Headquarters",
    .desc = "The old bank, sandbagged and fortified. Regulators watch the street from the "
            "windows, and a man with a clipboard is counting something.",
    .exits = exits_regulators, .nexits = COUNT(exits_regulators),
    .actions = actions_regulators, .nactions = COUNT(actions_regulators),
  },
  {
    .id = "gunrunners", .name = "Gun Runners",
    .desc = "A machine shop that turns scrap into firearms with alarming enthusiasm. The air "
            "is full of metal dust and the sound of a lathe.",
    .exits = exits_gunrunners, .nexits = COUNT(exits_gunrunners),
    .npcs = npcs_gunrunners, .nnpcs = COUNT(npcs_gunrunners),
    .actions = actions_gunrunners, .nactions = COUNT(actions_gunrunners),
  },
  {
    .id = "library", .name = "Followers' Library",
    .desc = "Shelves of books in a building with a roof, which in the Boneyard is a kind of "
            "miracle. Nicole is at the desk, reading something she has read before.",
    .exits = exits_library, .nexits = COUNT(exits_library),
    .npcs = npcs_library, .nnpcs = COUNT(npcs_library),
    .actions = actions_library, .nactions = COUNT(actions_library),
  },
  {
    .id = "subway", .name = "Old Subway",
    .desc = "A stairwell down to a pre-war station, lit by one work lamp at the bottom. The "
            "tracks run away into dark that smells of standing water and something older.",
    .exits = exits_subway, .nexits = COUNT(exits_subway),
    .actions = actions_subway, .nactions = COUNT(actions_subway),
  },
  {
    .id = "range", .name = "Gun Runners Test Range",
    .desc = "A firing range cut into a hillside, with sandbags, a shot-up car, and a testing "
            "shed at the far end. Something chitinous is moving behind the berm.",
    .exits = exits_range, .nexits = COUNT(exits_range),
    .actions = actions_range, .nactions = COUNT(actions_range),
  },
};

static const Npc *const boneyard_npcs[] = { &razor, &nicole, &rook };

const Location loc_boneyard = {
  .id = "boneyard", .name = "The Boneyard", .travel_days = 3, .danger = 2,
  .entry = "gate",
  .intro = "The bones of a city, with people living in the ribcage.",
  .areas = boneyard_areas, .nareas = COUNT(boneyard_areas),
  .npcs = boneyard_npcs, .nnpcs = COUNT(boneyard_npcs),
};
