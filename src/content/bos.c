#include "content.h"
#include "ui.h"

static void reveal_mariposa(Game *g) {
  int index = find_location("mariposa");
  if (index >= 0) g->discovered[index] = 1;
  set_flag(g, F_mariposa_known, 1);
}

/* The trial is the Glow: climb into the crater, come back with the annex readout. */
static void give_glow_trial(Game *g) {
  if (player_flag(g, F_glow_quest)) return;
  set_flag(g, F_glow_quest, 1);
  int index = find_location("glow");
  if (index >= 0) g->discovered[index] = 1;
  advance_quest(g, Q_glow, 1);
  ui_event("info", "The gatekeeper marks a crater south of the Boneyard on your map. \"A rope "
                   "and some Rad-X. Do not be clever about it.\"");
}

static int glow_readout_ready(Game *g) {
  return has_item(g, I_GLOWDISK) && !player_flag(g, F_bos_trial_done);
}

static void glow_trial_won(Game *g) {
  if (player_flag(g, F_bos_trial_done)) return;
  set_flag(g, F_bos_trial_done, 1);
  set_flag(g, F_bos_met, 1);
  advance_quest(g, Q_glow, 3);
  rep_add(g, REP_BOS, 15);
  gain_xp(g, 250);
  ui_event("good", "The gatekeeper turns the readout over twice, then steps aside. \"You went "
                   "down and came back up. The Elder is through the hall.\"");
}

static int needs_trial(Game *g) { return !player_flag(g, F_bos_trial_done); }
static int trial_done(Game *g) { return player_flag(g, F_bos_trial_done); }

static void enter_bunker(Game *g) {
  int hall = find_area(&loc_bos, "hall");
  enter_area(g, find_location("bos"), hall >= 0 ? hall : 0);
}

static void shop_armory(Game *g) { shop_open(g, &SHOP_BOS); }

static void grant_armor(Game *g) {
  if (player_flag(g, F_power_armor_granted)) return;
  set_flag(g, F_power_armor_granted, 1);
  set_flag(g, F_cathedral_known, 1);
  g->discovered[find_location("cathedral")] = 1;
  g->discovered[find_location("mariposa")] = 1;
  g->discovered[find_location("boneyard")] = 1;
  add_item(g, I_POWERARMOR, 1);
  add_item(g, I_LASERRIFLE, 1);
  add_item(g, I_CELLS, 40);
  g->p.caps += 500;
  advance_quest(g, Q_bos, 2);
  rep_add(g, REP_BOS, 25);
  gain_xp(g, 500);
  ui_event("good", "Two scribes bring out power armor and a laser rifle. The armor smells of "
                   "oil and cold metal. It fits.");
  ui_event("info", "The Elder marks the Cathedral and Mariposa on your map.");
}

static int can_report(Game *g) {
  return player_flag(g, F_vats_seen) && !player_flag(g, F_power_armor_granted);
}

/* ------------------------------------------------------------------ Gatekeeper */

static const DialogOption gatekeeper_options[] = {
  { .label = "I want to speak with your Elder.", .next = "why" },
  { .label = "I will take your trial.", .next = "trial", .avail = needs_trial,
    .extra = give_glow_trial },
  { .label = "I brought back a readout from the Glow.", .next = "glow_done",
    .avail = glow_readout_ready, .take_item = ITEM_TAKE(I_GLOWDISK),
    .extra = glow_trial_won },
  { .label = "Goodbye.", .next = NULL },
};

static const DialogNode gatekeeper_nodes[] = {
  {
    .id = "start",
    .text = "A paladin in black and red power armor stands in front of a blast door with a "
            "laser rifle held across his chest. \"The Brotherhood does not recruit. The "
            "Brotherhood considers. State your business.\"",
    .options = gatekeeper_options, .noptions = COUNT(gatekeeper_options),
  },
  {
    .id = "why",
    .text = "\"The Elder decides what the Brotherhood knows. Before you see the Elder, you "
            "prove you are worth the air. Not with a knife and not with a speech. There is a "
            "crater south of the Boneyard where the war is still going on. Go down into it.\"",
    .options = gatekeeper_options, .noptions = COUNT(gatekeeper_options),
  },
  {
    .id = "trial",
    .text = "\"The annex at the bottom still has power, and it still has its records. Bring me "
            "its technical readout and your skin still on, and we will talk about the Elder. "
            "A rope and some Rad-X, if you want to be sensible about it.\"",
    .options = gatekeeper_options, .noptions = COUNT(gatekeeper_options),
  },
  {
    .id = "glow_done",
    .text = "He breaks the seal, reads the first page, and passes it to a scribe without a word. "
            "\"Then you are an initiate. The Elder is through the hall. Do not touch anything "
            "on your way.\"",
    .end = 1,
  },
};

static const Npc gatekeeper = {
  .id = "gatekeeper", .name = "Gatekeeper", .nodes = gatekeeper_nodes,
  .nnodes = COUNT(gatekeeper_nodes),
};

/* ------------------------------------------------------------------ Elder */

static const char *elder_start(Game *g) {
  if (player_flag(g, F_power_armor_granted)) return "after";
  if (can_report(g)) return "report";
  if (player_flag(g, F_bos_quest)) return "quest";
  return "start";
}

static const DialogOption elder_options[] = {
  { .label = "Tell me about the Brotherhood.", .next = "brotherhood" },
  { .label = "What is happening at Mariposa?", .next = "mariposa" },
  { .label = "I will go to Mariposa.", .next = "accept", .extra = reveal_mariposa },
  { .label = "I will return.", .next = NULL },
};

static const DialogOption elder_report_options[] = {
  { .label = "Accept the armor.", .next = "gift", .xp = 300, .extra = grant_armor },
};

static const DialogNode elder_nodes[] = {
  {
    .id = "start",
    .text = "The Elder is old, scarred, and entirely without ceremony. \"You came back out of "
            "the Glow. That tells me you are stubborn. It does not tell me you are useful.\"",
    .options = elder_options, .noptions = COUNT(elder_options),
  },
  {
    .id = "brotherhood",
    .text = "\"We kept the technology that ended the world, and we kept it from ending it "
            "again. That is the whole of our politics. Now we have found something worse than "
            "a bomb: an army that recruits itself.\"",
    .options = elder_options, .noptions = COUNT(elder_options),
  },
  {
    .id = "mariposa",
    .quest_on_enter = QUEST_SET(Q_bos), .stage_on_enter = 1,
    .text = "\"A pre-war military base south of here. Our scouts saw super mutants going in "
            "and not coming out. Bring me proof of what is inside, and the Brotherhood will "
            "stop pretending the war is over.\"",
    .options = elder_options, .noptions = COUNT(elder_options),
  },
  {
    .id = "accept",
    .flag_on_enter = FLAG_SET(F_bos_quest),
    .quest_on_enter = QUEST_SET(Q_bos), .stage_on_enter = 1,
    .text = "\"Mariposa is on your map. Do not bring me rumours. Bring me a holodisk, a "
            "prisoner, or a very good reason why neither exists.\"",
    .end = 1,
  },
  {
    .id = "report",
    .text = "You describe the vats, the tanks, the things floating in them. The Elder listens "
            "with his hands folded. When you finish, he is quiet for a long time. \"Then it is "
            "worse than we thought. You have earned more than thanks.\"",
    .options = elder_report_options, .noptions = COUNT(elder_report_options),
  },
  {
    .id = "gift",
    .text = "\"Power armor, a laser rifle, and the location of the thing that made those "
            "monsters. The Cathedral, east of the Boneyard. Finish it.\"",
    .end = 1,
  },
  {
    .id = "quest",
    .text = "\"Mariposa. I have not changed my mind about what I need. Go and see.\"",
    .end = 1,
  },
  {
    .id = "after",
    .text = "\"You wear our armor now. Try to make it mean something.\"",
    .end = 1,
  },
};

static const Npc elder = {
  .id = "elder", .name = "Elder", .start = elder_start,
  .nodes = elder_nodes, .nnodes = COUNT(elder_nodes),
};

/* ------------------------------------------------------------------ Vree */

static int patrol_offer_available(Game *g) {
  return !player_flag(g, F_patrol_quest) && !player_flag(g, F_patrol_returned)
         && !has_item(g, I_PATROLTAGS);
}
static int patrol_tags_ready(Game *g) {
  return has_item(g, I_PATROLTAGS) && !player_flag(g, F_patrol_returned);
}
static int fev_ready(Game *g) {
  return has_item(g, I_HOLO_FEV) && !player_flag(g, F_fev_analyzed);
}
static int vree_favor_available(Game *g) {
  return !player_flag(g, F_favor_vree) && rep_at_least(g, REP_BOS, 40);
}

static void patrol_reward(Game *g) {
  rep_add(g, REP_BOS, 25);
  karma_add(g, 10);
}

static void analyse_fev(Game *g) {
  set_flag(g, F_fev_analyzed, 1);
  set_flag(g, F_cathedral_known, 1);
  g->discovered[find_location("cathedral")] = 1;
  rep_add(g, REP_BOS, 10);
  gain_xp(g, 200);
  ui_event("good", "Vree reads the holodisk twice, then copies it onto three separate "
                   "terminals. \"This is not research. This is a confession. The Master was "
                   "one of ours, once. The Cathedral is on your map.\"");
}

static const DialogOption vree_options[] = {
  { .label = "What do the scribes do here?", .next = "work" },
  { .label = "I am looking for a lost patrol.", .next = "patrol_offer",
    .avail = patrol_offer_available },
  { .label = "I found your patrol's holotags.", .next = "patrol_done",
    .avail = patrol_tags_ready, .take_item = ITEM_TAKE(I_PATROLTAGS),
    .set_flag = FLAG_SET(F_patrol_returned), .advance_quest = QUEST_SET(Q_patrol),
    .stage = 3, .caps = 300, .xp = 300, .extra = patrol_reward },
  { .label = "Can you read this Mariposa holodisk?", .next = "fev", .avail = fev_ready,
    .extra = analyse_fev },
  { .label = "The Brotherhood seems to have accepted me.", .next = "favor",
    .avail = vree_favor_available, .set_flag = FLAG_SET(F_favor_vree),
    .give_item = ITEM_GIVE(I_CELLS), .give_qty = 20, .xp = 100 },
  { .label = "Goodbye.", .next = NULL },
};

static const DialogNode vree_nodes[] = {
  {
    .id = "start",
    .text = "Scribe Vree works at a bench covered in dismantled laser rifles. She looks at "
            "you the way she looks at a component that might be about to fail. \"The Elder says "
            "you are useful. I have not decided. Ask your question.\"",
    .options = vree_options, .noptions = COUNT(vree_options),
  },
  {
    .id = "work",
    .text = "\"We keep the machines alive. Every rifle, every pump, every vault door. The "
            "wasteland thinks technology is a pile of loot. It is a set of habits, and we are "
            "the only ones still practising.\"",
    .options = vree_options, .noptions = COUNT(vree_options),
  },
  {
    .id = "patrol_offer",
    .flag_on_enter = FLAG_SET(F_patrol_quest),
    .quest_on_enter = QUEST_SET(Q_patrol), .stage_on_enter = 1,
    .text = "\"Knight Varus took six people to Mariposa nine days ago and stopped reporting on "
            "the fourth. The Elder will not send another patrol into that base. I am asking "
            "you instead. Find out what happened. If there are holotags, bring them home.\"",
    .options = vree_options, .noptions = COUNT(vree_options),
  },
  {
    .id = "patrol_done",
    .text = "Vree reads each tag and sets it down in a row, straightening them without "
            "noticing she is doing it. \"Varus. Cooper. Hale. Three of six. Thank you. The "
            "Brotherhood does not say that often, and means it less often.\"",
    .end = 1,
  },
  {
    .id = "fev",
    .text = "Vree slots the disk without asking permission. The terminal fills with vat "
            "schematics, failure rates, and a name she recognises. Her face does not change, "
            "which is how you know it is bad.",
    .end = 1,
  },
  {
    .id = "favor",
    .text = "Vree signs a requisition slip with a scribble that could be anything. \"Twenty "
            "microfusion cells. I have written that they were expended in testing. Try not to "
            "make me a liar.\"",
    .options = vree_options, .noptions = COUNT(vree_options),
  },
};

static const Npc vree = {
  .id = "vree", .name = "Scribe Vree", .nodes = vree_nodes, .nnodes = COUNT(vree_nodes),
};

/* ------------------------------------------------------------------ areas */

static const Action actions_gate[] = {
  { "Enter the bunker", trial_done, enter_bunker },
};
static const char *const npcs_gate[] = { "gatekeeper" };

static const Exit exits_hall[] = {
  { "Back to the gate", "out", "gate" },
  { "The Elder's chamber", "north", "elder" },
  { "The armory", "east", "armory" },
  { "The scribes' workshop", "west", "workshop" },
};

static const Exit exits_elder[] = { { "Back to the hall", "south", "hall" } };
static const char *const npcs_elder[] = { "elder" };

static const Exit exits_armory[] = { { "Back to the hall", "west", "hall" } };
static const Action actions_armory[] = { { "Browse the armory", NULL, shop_armory } };

static const Exit exits_workshop[] = { { "Back to the hall", "east", "hall" } };
static const char *const npcs_workshop[] = { "vree" };

static const Area bos_areas[] = {
  {
    .id = "gate", .name = "Bunker Gate",
    .desc = "A steel door set into a hillside, lit by two floodlights and guarded by a man in "
            "power armor. The Brotherhood does not advertise, but it does not hide either.",
    .actions = actions_gate, .nactions = COUNT(actions_gate),
    .npcs = npcs_gate, .nnpcs = COUNT(npcs_gate),
    .worldmap = 1,
  },
  {
    .id = "hall", .name = "Great Hall",
    .desc = "A vaulted room of clean concrete and humming machines. Initiates in robes move "
            "with purpose. A banner in black and red hangs above the far door.",
    .exits = exits_hall, .nexits = COUNT(exits_hall),
  },
  {
    .id = "elder", .name = "Elder's Chamber",
    .desc = "A round table, a map of the region, and an old man in a plain robe who looks at "
            "you as if he has already read your file.",
    .exits = exits_elder, .nexits = COUNT(exits_elder),
    .npcs = npcs_elder, .nnpcs = COUNT(npcs_elder),
  },
  {
    .id = "armory", .name = "Armory",
    .desc = "Racks of energy weapons in perfect order. A scribe watches you from behind a "
            "counter with the expression of a librarian guarding irreplaceable books.",
    .exits = exits_armory, .nexits = COUNT(exits_armory),
    .actions = actions_armory, .nactions = COUNT(actions_armory),
  },
  {
    .id = "workshop", .name = "Scribes' Workshop",
    .desc = "A long room of benches, half-repaired machines, and schematics pinned three deep "
            "to every wall. Vree is the only person in here who looks up when you enter.",
    .exits = exits_workshop, .nexits = COUNT(exits_workshop),
    .npcs = npcs_workshop, .nnpcs = COUNT(npcs_workshop),
  },
};

static const Npc *const bos_npcs[] = { &gatekeeper, &elder, &vree };

const Location loc_bos = {
  .id = "bos", .name = "Brotherhood of Steel", .travel_days = 3, .danger = 1,
  .entry = "gate",
  .intro = "A bunker full of the only people in the wasteland who still know how their "
           "machines work.",
  .areas = bos_areas, .nareas = COUNT(bos_areas),
  .npcs = bos_npcs, .nnpcs = COUNT(bos_npcs),
};
