#include "content.h"
#include "ui.h"

static void rats_won(Game *g) {
  if (player_flag(g, F_rats_dead)) return;
  set_flag(g, F_rats_dead, 1);
  gain_xp(g, 100);
  ui_event("good", "The last rat drags itself into a vent and stops moving.");
}

static void fight_rats(Game *g) {
  const EnemyDef *group[] = { &E_RAT, &E_RAT };
  combat_start(g, group, 2, 4, rats_won);
}

static int rats_here(Game *g) { return !player_flag(g, F_rats_dead); }

static void read_terminal(Game *g) {
  set_flag(g, F_v15_terminal_read, 1);
  advance_quest(g, Q_chip, 2);
  g->discovered[find_location("hub")] = 1;
  g->discovered[find_location("necropolis")] = 1;
  gain_xp(g, 150);
  ui_event("good", "The terminal wakes up. Vault 15's water chip was removed years ago, "
                   "logged as transferred to a maintenance depot beneath Necropolis.");
  ui_event("info", "Coordinates for the Hub and Necropolis are now on your map.");
}

static int terminal_available(Game *g) { return !player_flag(g, F_v15_terminal_read); }

static void search_lockers(Game *g) {
  set_flag(g, F_v15_lockers, 1);
  add_item(g, I_AMMO10, 24);
  add_item(g, I_STIMPAK, 2);
  add_item(g, I_V15KEY, 1);
  ui_event("loot", "You find 24 rounds, two stimpaks, and a Vault 15 keycard in a dead "
                   "man's pocket.");
}

static int lockers_available(Game *g) { return !player_flag(g, F_v15_lockers); }

/* ------------------------------------------------------------------ scavenger */

static const char *scavenger_start(Game *g) {
  if (player_flag(g, F_v15_scavenger)) return "gone";
  return "start";
}

static const DialogOption scavenger_options[] = {
  { "What happened here?", "story", NULL, 0, 0, 0, 0, 0, 0, 0, 0, NULL },
  { "Do you need help?", "help", NULL, 0, 0, 0, 0, 0, 0, 0, 0, NULL },
  { "I have to go.", "end", NULL, 0, 0, 0, 0, 0, 0, 0, 0, NULL },
};

static const DialogOption scavenger_help_options[] = {
  { "Take the keycard.", NULL, NULL, 0, ITEM_GIVE(I_V15KEY), 1, 0, 100, 0, 0, 0, NULL },
};

static const DialogNode scavenger_nodes[] = {
  {
    .id = "start",
    .text = "A man is propped against the wall of the vault entrance with a wound in his "
            "side that he is not looking at. \"You are from a vault. You have that look. "
            "Clean.\"",
    .options = scavenger_options, .noptions = COUNT(scavenger_options),
  },
  {
    .id = "story",
    .text = "\"Vault 15 opened forty years ago and never closed again. People came, people "
            "went, people took everything that was not bolted down. Then the rats came. The "
            "water chip was gone long before that, logged as sent to the depot under "
            "Necropolis.\"",
    .options = scavenger_options, .noptions = COUNT(scavenger_options),
  },
  {
    .id = "help",
    .flag_on_enter = FLAG_SET(F_v15_scavenger),
    .quest_on_enter = QUEST_SET(Q_chip), .stage_on_enter = 2,
    .text = "\"Take the keycard. It opens the command level; the terminal there will tell "
            "you the rest. I am going to sit here for a while.\"",
    .options = scavenger_help_options, .noptions = COUNT(scavenger_help_options),
  },
  {
    .id = "gone",
    .text = "The scavenger has stopped answering. He looks peaceful, which is the worst "
            "part.",
    .end = 1,
  },
  {
    .id = "end",
    .text = "\"Go on, then. The rats are in the lower level. Mind the dark.\"",
    .end = 1,
  },
};

static const Npc scavenger = {
  .id = "scavenger", .name = "dying scavenger", .start = scavenger_start,
  .nodes = scavenger_nodes, .nnodes = COUNT(scavenger_nodes),
};

/* ------------------------------------------------------------------ areas */

static const Exit exits_outside[] = { { "Enter Vault 15", "in", "entrance" } };
static const Action actions_outside[] = {
  { "Deal with the rats", rats_here, fight_rats },
};

static const Exit exits_entrance[] = {
  { "Back outside", "out", "outside" },
  { "Down to the command level", "down", "command" },
};
static const char *const npcs_entrance[] = { "scavenger" };
static const Action actions_entrance[] = {
  { "Search the dead scavenger's pockets", lockers_available, search_lockers },
};

static const Exit exits_command[] = { { "Back up", "up", "entrance" } };
static const Action actions_command[] = {
  { "Use the vault terminal", terminal_available, read_terminal },
};

static const Npc *const v15_npcs[] = { &scavenger };

static const Area vault15_areas[] = {
  {
    .id = "outside", .name = "Vault 15 Entrance",
    .desc = "A vault door hangs open at an angle, half buried in blown sand. The number 15 "
            "is still legible above it. The ground around the entrance is chewed up by small "
            "claws and littered with bones.",
    .exits = exits_outside, .nexits = COUNT(exits_outside),
    .actions = actions_outside, .nactions = COUNT(actions_outside),
    .worldmap = 1,
  },
  {
    .id = "entrance", .name = "Vault 15 Atrium",
    .desc = "The atrium has been stripped to the concrete. Empty doorframes, dead lights, "
            "and a smell like wet fur. A dying man sits against the wall with a pistol he no "
            "longer has the strength to lift.",
    .exits = exits_entrance, .nexits = COUNT(exits_entrance),
    .npcs = npcs_entrance, .nnpcs = COUNT(npcs_entrance),
    .actions = actions_entrance, .nactions = COUNT(actions_entrance),
  },
  {
    .id = "command", .name = "Command Level",
    .desc = "A dark room of dead screens and one that still glows faintly green, running a "
            "maintenance log nobody has read in decades.",
    .exits = exits_command, .nexits = COUNT(exits_command),
    .actions = actions_command, .nactions = COUNT(actions_command),
  },
};

const Location loc_vault15 = {
  .id = "vault15", .name = "Vault 15", .travel_days = 2, .danger = 2,
  .entry = "outside",
  .intro = "An open vault, picked clean by forty years of scavengers.",
  .areas = vault15_areas, .nareas = COUNT(vault15_areas),
  .npcs = v15_npcs, .nnpcs = COUNT(v15_npcs),
};
