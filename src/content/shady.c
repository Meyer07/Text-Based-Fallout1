#include "content.h"
#include "ui.h"

static void ian_joins(Game *g);
static int tandi_present(Game *g);

static void reveal_vault15(Game *g) {
  int index = find_location("vault15");
  if (index >= 0) g->discovered[index] = 1;
}

static void reveal_wasteland(Game *g) {
  const char *ids[] = { "hub", "junktown", "bos" };
  for (int i = 0; i < 3; i++) {
    int index = find_location(ids[i]);
    if (index >= 0) g->discovered[index] = 1;
  }
}

static int tandi_reward_ready(Game *g) {
  return player_flag(g, F_tandi_rescued) && quest_stage(g, Q_tandi) < 2;
}

static int scorpion_reward_ready(Game *g) {
  return player_flag(g, F_scorpions_dead) && quest_stage(g, Q_scorpions) < 2;
}

/* ------------------------------------------------------------------ combat hooks */

static void scorpions_won(Game *g) {
  if (player_flag(g, F_scorpions_dead)) return;
  set_flag(g, F_scorpions_dead, 1);
  advance_quest(g, Q_scorpions, 2);
  gain_xp(g, 150);
  ui_event("good", "The last radscorpion curls up and stops moving. The cave is quiet.");
}

static void khan_camp_won(Game *g) {
  if (player_flag(g, F_tandi_rescued)) return;
  set_flag(g, F_tandi_rescued, 1);
  set_flag(g, F_tandi_quest, 1);
  advance_quest(g, Q_tandi, 1);
  gain_xp(g, 200);
  ui_event("good", "Tandi is tied to a post at the back of the camp. She looks furious "
                   "rather than frightened. \"About time,\" she says.");
}

/* ------------------------------------------------------------------ actions */

static void clear_cave(Game *g) {
  const EnemyDef *group[] = { &E_RADSCORPION, &E_RADSCORPION, &E_RADSCORPION };
  combat_start(g, group, 3, 5, scorpions_won);
}

static int cave_has_scorpions(Game *g) { return !player_flag(g, F_scorpions_dead); }

static void attack_khans(Game *g) {
  const EnemyDef *group[] = { &E_KHAN, &E_KHAN, &E_KHAN };
  combat_start(g, group, 3, 7, khan_camp_won);
}

static void pay_ransom(Game *g) {
  if (g->p.caps < 100) {
    ui_event("warn", "You cannot afford the ransom.");
    return;
  }
  g->p.caps -= 100;
  set_flag(g, F_tandi_rescued, 1);
  set_flag(g, F_tandi_quest, 1);
  advance_quest(g, Q_tandi, 1);
  gain_xp(g, 100);
  ui_event("good", "The Khans count your caps twice, then cut Tandi loose. She walks out "
                   "without thanking them.");
}

static int ransom_available(Game *g) {
  return !player_flag(g, F_tandi_rescued) && g->p.caps >= 100;
}

/* ------------------------------------------------------------------ Seth */

static const char *seth_start(Game *g) {
  if (player_flag(g, F_scorpions_dead)) return "thanks";
  return "start";
}

static const DialogOption seth_start_options[] = {
  { "What is this place?", "town", NULL, 0, 0, 0, 0, 0, 0, 0, 0, NULL },
  { "You look like you have a problem.", "scorpions", NULL, 0, 0, 0, 0, 0, 0, 0, 0, NULL },
  { "I am looking for a place called Vault 15.", "vault15", NULL, 0, 0, 0, 0, 0, 0, 0, 0, reveal_vault15 },
  { "Just passing through.", NULL, NULL, 0, 0, 0, 0, 0, 0, 0, 0, NULL },
};

static const DialogOption seth_scorpion_options[] = {
  { "I will clear the cave.", "accept", NULL, 0, 0, 0, 0, 0, 0, 0, 0, NULL },
  { "Not my problem.", "start", NULL, 0, 0, 0, 0, 0, 0, 0, 0, NULL },
};

static const DialogOption seth_thanks_options[] = {
  { "About that reward.", "reward", scorpion_reward_ready, 0, 0, 0, 0, 0, 0, 0, 0, NULL },
  { "What is this place?", "town", NULL, 0, 0, 0, 0, 0, 0, 0, 0, NULL },
  { "I have to go.", NULL, NULL, 0, 0, 0, 0, 0, 0, 0, 0, NULL },
};

static const DialogOption seth_reward_options[] = {
  { "Take the caps.", NULL, NULL, 0, 0, 0, 0, 0, 150, 0, 0, NULL },
};

static const DialogNode seth_nodes[] = {
  {
    .id = "start",
    .text = "A man in leathers watches the road with the patience of somebody who has been "
            "robbed before. \"Shady Sands. We grow food, we keep a wall, we do not ask where "
            "you came from. What do you want?\"",
    .options = seth_start_options, .noptions = COUNT(seth_start_options),
  },
  {
    .id = "town",
    .text = "\"Aradesh leads. His daughter Tandi does most of the arguing. The well is good, "
            "the walls are low, and there is a cave west of here full of radscorpions that "
            "keep eating our hunters.\"",
    .options = seth_start_options, .noptions = COUNT(seth_start_options),
  },
  {
    .id = "scorpions",
    .text = "\"The cave. Three of the big ones, maybe more. I will pay in caps and in "
            "gratitude, and only one of those spends.\"",
    .options = seth_scorpion_options, .noptions = COUNT(seth_scorpion_options),
  },
  {
    .id = "accept",
    .flag_on_enter = FLAG_SET(F_scorpion_quest),
    .quest_on_enter = QUEST_SET(Q_scorpions), .stage_on_enter = 1,
    .text = "\"West of town, past the last house. Try not to die in the doorway; it puts the "
            "children off their food.\"",
    .end = 1,
  },
  {
    .id = "vault15",
    .text = "\"The old vault? A day east. Nobody has come out of it in years. Aradesh knows "
            "more. He likes visitors who listen.\"",
    .end = 1,
  },
  {
    .id = "thanks",
    .text = "\"The cave is quiet. The hunters went back in this morning and came out with "
            "their own legs. That is the best news we have had all season.\"",
    .options = seth_thanks_options, .noptions = COUNT(seth_thanks_options),
  },
  {
    .id = "reward",
    .text = "Seth counts out caps from a pouch, then adds a few more. \"Do not tell Aradesh. "
            "He thinks I cannot count.\"",
    .quest_on_enter = QUEST_SET(Q_scorpions), .stage_on_enter = 2,
    .options = seth_reward_options, .noptions = COUNT(seth_reward_options),
  },
};

static const Npc seth = {
  .id = "seth", .name = "Seth", .start = seth_start,
  .nodes = seth_nodes, .nnodes = COUNT(seth_nodes),
};

/* ------------------------------------------------------------------ Aradesh */

static const char *aradesh_start(Game *g) {
  if (player_flag(g, F_tandi_rescued)) return "reunited";
  if (player_flag(g, F_briefed)) return "start";
  return "start";
}

static const DialogOption aradesh_reunited_options[] = {
  { "About the rescue.", "reward", tandi_reward_ready, 0, 0, 0, 0, 0, 0, 0, 0, NULL },
  { "I am looking for a water chip.", "vaults", NULL, 0, 0, 0, 0, 0, 0, 0, 0, NULL },
  { "I should go.", NULL, NULL, 0, 0, 0, 0, 0, 0, 0, 0, NULL },
};

static const DialogOption aradesh_options[] = {
  { "Tell me about Tandi.", "tandi", NULL, 0, 0, 0, 0, 0, 0, 0, 0, NULL },
  { "I am looking for a water chip.", "vaults", NULL, 0, 0, 0, 0, 0, 0, 0, 0, reveal_vault15 },
  { "What can you tell me about the wasteland?", "wasteland", NULL, 0, 0, 0, 0, 0, 0, 0, 0, reveal_wasteland },
  { "I should go.", NULL, NULL, 0, 0, 0, 0, 0, 0, 0, 0, NULL },
};

static const DialogOption aradesh_tandi_options[] = {
  { "I will bring her back.", "tandi_accept", NULL, 0, 0, 0, 0, 0, 0, 0, 0, NULL },
  { "What can you pay?", "tandi_pay", NULL, 0, 0, 0, 0, 0, 0, 0, 0, NULL },
  { "Not now.", "start", NULL, 0, 0, 0, 0, 0, 0, 0, 0, NULL },
};

static const DialogOption aradesh_reward_options[] = {
  { "Take the caps.", NULL, NULL, 0, 0, 0, 0, 0, 200, 0, 0, NULL },
};

static const DialogNode aradesh_nodes[] = {
  {
    .id = "start",
    .text = "Aradesh's house is cool and full of the smell of stored grain. He is old in the "
            "way that dry wood is old, and he does not offer you a chair. \"You are from the "
            "vault. The one east of here. I have heard of it.\"",
    .options = aradesh_options, .noptions = COUNT(aradesh_options),
  },
  {
    .id = "tandi",
    .text = "\"My daughter. Three nights ago the Khans came through the west wall and took "
            "her. They want caps; they always want caps. I have grain and tools and no caps "
            "worth the name.\"",
    .options = aradesh_tandi_options, .noptions = COUNT(aradesh_tandi_options),
  },
  {
    .id = "tandi_accept",
    .flag_on_enter = FLAG_SET(F_tandi_quest),
    .quest_on_enter = QUEST_SET(Q_tandi), .stage_on_enter = 1,
    .text = "\"Their camp is east of town, past the dead orchard. Go carefully, vault dweller. "
            "I have already lost one daughter to the world outside.\"",
    .end = 1,
  },
  {
    .id = "tandi_pay",
    .text = "\"Two hundred caps, if she comes back alive. My whole council thinks that is "
            "too much. My whole council has never had a daughter.\"",
    .options = aradesh_tandi_options, .noptions = COUNT(aradesh_tandi_options),
  },
  {
    .id = "vaults",
    .text = "\"Vault 15 is a day east. Empty the last time anyone looked. There are other "
            "vaults, further out; the traders speak of one under the ruins of Necropolis. Ask "
            "the Water Merchants in the Hub. They know where water comes from.\"",
    .end = 1,
  },
  {
    .id = "wasteland",
    .text = "\"The Hub is the biggest town left, west of here. Junktown has a sheriff and a "
            "casino and no idea which one runs the place. Beyond that, ghouls, raiders, and "
            "things the Brotherhood of Steel keeps to itself.\"",
    .options = aradesh_options, .noptions = COUNT(aradesh_options),
  },
  {
    .id = "reunited",
    .text = "Tandi is arguing with her father about the wall when you walk in. Aradesh stops "
            "mid-sentence and looks at you for a long moment. \"You brought her back.\"",
    .options = aradesh_reunited_options, .noptions = COUNT(aradesh_reunited_options),
  },
  {
    .id = "reward",
    .text = "Aradesh counts out two hundred caps and pushes them across the table. \"There is "
            "more if you stay. There is always more work.\"",
    .quest_on_enter = QUEST_SET(Q_tandi), .stage_on_enter = 2,
    .options = aradesh_reward_options, .noptions = COUNT(aradesh_reward_options),
  },
};

static const Npc aradesh = {
  .id = "aradesh", .name = "Aradesh", .start = aradesh_start,
  .nodes = aradesh_nodes, .nnodes = COUNT(aradesh_nodes),
};

/* ------------------------------------------------------------------ Ian */

static int ian_can_join(Game *g) { return !player_flag(g, F_ian_joined) && g->p.caps >= 100; }

static int ian_free(Game *g) {
  return !player_flag(g, F_ian_joined) && player_flag(g, F_tandi_rescued);
}

static const char *ian_start(Game *g) {
  if (player_flag(g, F_ian_joined)) return "joined";
  return "start";
}

static const DialogOption ian_options[] = {
  { "Hire on. (100 caps)", "paid", ian_can_join, FLAG_SET(F_ian_joined), 0, 0, 0, 0, -100, 0, 0, ian_joins },
  { "You owe Shady Sands. Come with me.", "free", ian_free, FLAG_SET(F_ian_joined), 0, 0, 0, 0, 0, 0, 0, ian_joins },
  { "Tell me about yourself.", "story", NULL, 0, 0, 0, 0, 0, 0, 0, 0, NULL },
  { "Later.", NULL, NULL, 0, 0, 0, 0, 0, 0, 0, 0, NULL },
};

static const DialogNode ian_nodes[] = {
  {
    .id = "start",
    .text = "A thin man in a patched jacket is cleaning a pistol he clearly does not need to "
            "clean. \"Ian. I shoot things for people who can pay, and I am between people.\"",
    .options = ian_options, .noptions = COUNT(ian_options),
  },
  {
    .id = "story",
    .text = "\"Worked caravans out of the Hub until a deathclaw ate the caravan. Then I "
            "worked for the Khans until they stopped paying. Now I am here, which tells you "
            "how the last two worked out.\"",
    .options = ian_options, .noptions = COUNT(ian_options),
  },
  {
    .id = "paid",
    .text = "\"Pleasure doing business. Try not to walk in front of me.\"",
    .end = 1,
  },
  {
    .id = "free",
    .text = "\"I owed Aradesh a debt. This makes us even, and you get a gun at your side. "
            "Everybody wins except whoever we shoot.\"",
    .end = 1,
  },
  {
    .id = "joined",
    .text = "\"Still standing. Still paid, I hope.\"",
    .end = 1,
  },
};

static const Npc ian = {
  .id = "ian", .name = "Ian", .start = ian_start,
  .nodes = ian_nodes, .nnodes = COUNT(ian_nodes),
};

/* ------------------------------------------------------------------ Tandi */

static const DialogOption tandi_options[] = {
  { "Probably both.", "both", NULL, 0, 0, 0, 0, 0, 0, 0, 0, NULL },
  { "Stay out of trouble.", "trouble", NULL, 0, 0, 0, 0, 0, 0, 0, 0, NULL },
};

static const DialogNode tandi_nodes[] = {
  {
    .id = "start",
    .text = "Tandi is helping stack water barrels and managing to make it look like a "
            "punishment for the barrels. \"You are the vault one. You shot your way into the "
            "Khans' camp for me. That was either brave or stupid.\"",
    .options = tandi_options, .noptions = COUNT(tandi_options),
  },
  {
    .id = "both",
    .text = "\"That is what I thought. When my father dies, this town is going to need people "
            "who are both. Try to live long enough to be one of them.\"",
    .end = 1,
  },
  {
    .id = "trouble",
    .text = "\"Trouble finds me. I am told it is a family trait.\"",
    .end = 1,
  },
};

static const Npc tandi = {
  .id = "tandi", .name = "Tandi", .nodes = tandi_nodes, .nnodes = COUNT(tandi_nodes),
  .present = tandi_present,
};

static int tandi_present(Game *g) { return player_flag(g, F_tandi_rescued); }

static void ian_joins(Game *g) {
  join_companion(g, 0, 45);
  gain_xp(g, 75);
  ui_event("good", "Ian checks his pistol, spits, and falls in beside you.");
}

/* ------------------------------------------------------------------ areas */

static const Exit exits_gate[] = {
  { "Enter Shady Sands", "north", "street" },
};
static const char *const npcs_gate[] = { "seth" };

static const Exit exits_street[] = {
  { "Aradesh's house", "north", "hall" },
  { "Back to the gate", "south", "gate" },
  { "West, toward the cave", "west", "cave" },
  { "East, toward the dead orchard", "east", "khan" },
};
static const char *const npcs_street[] = { "ian", "tandi" };

static const Exit exits_hall[] = { { "Back to the street", "south", "street" } };
static const char *const npcs_hall[] = { "aradesh" };

static const Exit exits_cave[] = { { "Back to town", "east", "street" } };
static const Action actions_cave[] = {
  { "Fight the radscorpions", cave_has_scorpions, clear_cave },
};

static const Exit exits_khan[] = { { "Back to town", "west", "street" } };
static const Action actions_khan[] = {
  { "Attack the Khan camp", NULL, attack_khans },
  { "Pay the ransom (100 caps)", ransom_available, pay_ransom },
};

static const Area shady_areas[] = {
  {
    .id = "gate", .name = "Town Gate",
    .desc = "A wall of packed earth and salvaged sheet metal, chest high and patched in a "
            "dozen places. Beyond it, low houses and a windmill turning stubbornly.",
    .exits = exits_gate, .nexits = COUNT(exits_gate),
    .npcs = npcs_gate, .nnpcs = COUNT(npcs_gate),
    .worldmap = 1,
  },
  {
    .id = "street", .name = "Main Street",
    .desc = "Houses made of mud brick and car doors. A well in the middle of the road, a "
            "woman beating dust out of a rug, children chasing a dog that is not Dogmeat.",
    .exits = exits_street, .nexits = COUNT(exits_street),
    .npcs = npcs_street, .nnpcs = COUNT(npcs_street),
  },
  {
    .id = "hall", .name = "Aradesh's House",
    .desc = "A long room with a dirt floor swept smooth, sacks of grain stacked against one "
            "wall and a table covered in maps drawn on scrap paper.",
    .exits = exits_hall, .nexits = COUNT(exits_hall),
    .npcs = npcs_hall, .nnpcs = COUNT(npcs_hall),
  },
  {
    .id = "cave", .name = "Radscorpion Cave",
    .desc = "The cave smells of dust and something sour. Cracked carapace and small bones "
            "litter the entrance. Something moves in the dark, several somethings.",
    .exits = exits_cave, .nexits = COUNT(exits_cave),
    .actions = actions_cave, .nactions = COUNT(actions_cave),
  },
  {
    .id = "khan", .name = "Dead Orchard",
    .desc = "Rows of dead fruit trees, and beyond them tents made of hide and billboard "
            "canvas. A fire, three men, and a girl tied to a post who is doing most of the "
            "shouting.",
    .exits = exits_khan, .nexits = COUNT(exits_khan),
    .actions = actions_khan, .nactions = COUNT(actions_khan),
  },
};

static const Npc *const shady_npcs[] = { &seth, &aradesh, &ian, &tandi };

const Location loc_shady = {
  .id = "shadySands", .name = "Shady Sands", .travel_days = 2, .danger = 1,
  .entry = "gate",
  .intro = "A farming town behind a low wall, doing better than it should.",
  .areas = shady_areas, .nareas = COUNT(shady_areas),
  .npcs = shady_npcs, .nnpcs = COUNT(shady_npcs),
};
