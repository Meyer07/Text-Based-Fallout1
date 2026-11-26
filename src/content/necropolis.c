#include "content.h"
#include "ui.h"

static void chip_taken_hook(Game *g) {
  (void)g;
  ui_event("info", "The vault shakes. Somewhere above, something very heavy begins to move.");
}

static void vault_cleared(Game *g) {
  if (player_flag(g, F_necro_vault_open)) return;
  set_flag(g, F_necro_vault_open, 1);
  gain_xp(g, 300);
  ui_event("good", "The vault is quiet. The chip room is below, and the way is open.");
}

static void fight_vault_mutants(Game *g) {
  const EnemyDef *group[] = { &E_MUTANT, &E_MUTANT, &E_MUTANT };
  combat_start(g, group, 3, 7, vault_cleared);
}

static void sneak_vault(Game *g) {
  if (skill_check(&g->p, SK_SNEAK, -10)) {
    set_flag(g, F_necro_vault_open, 1);
    gain_xp(g, 200);
    ui_event("good", "You move between the pillars while the mutants argue about something "
                     "in a language that is mostly consonants. Nobody turns around.");
  } else {
    ui_event("bad", "A mutant stops mid-sentence and looks directly at you.");
    const EnemyDef *group[] = { &E_MUTANT, &E_MUTANT };
    combat_start(g, group, 2, 5, vault_cleared);
  }
}

static void fix_pump(Game *g) {
  int ok = skill_check(&g->p, SK_REPAIR, -5) || skill_check(&g->p, SK_SCIENCE, -10);
  if (ok) {
    set_flag(g, F_pump_fixed, 1);
    advance_quest(g, Q_pump, 2);
    rep_add(g, REP_NECROPOLIS, 40);
    karma_add(g, 20);
    gain_xp(g, 300);
    ui_event("good", "The pump coughs, shudders, and begins to move water. Somewhere below, "
                     "dry pipes fill with sound.");
  } else {
    ui_event("bad", "A seal splits and scalding water sprays across the room. You jump back "
                    "before it can do worse.");
    hurt_player(g, dice_range(3, 8));
  }
}

static void ask_about_mutants(Game *g) {
  set_flag(g, F_master_known, 1);
  set_flag(g, F_cathedral_known, 1);
  set_flag(g, F_mariposa_known, 1);
  g->discovered[find_location("mariposa")] = 1;
  g->discovered[find_location("cathedral")] = 1;
  gain_xp(g, 100);
  ui_event("info", "Set scratches a map into the dust: a military base to the south, "
                   "and a cathedral east of the Boneyard where the mutants go to pray.");
}

static int sample_here(Game *g) {
  return has_item(g, I_SAMPLE) && !player_flag(g, F_sample_filled);
}

static void fill_sample(Game *g) {
  set_flag(g, F_sample_filled, 1);
  advance_quest(g, Q_sample, 2);
  karma_add(g, -10);
  gain_xp(g, 100);
  ui_event("loot", "You fill Martha's vial from the reservoir tap. The water is grey and "
                   "moves in a way water should not.");
}

static int pump_broken(Game *g) { return !player_flag(g, F_pump_fixed); }
static int vault_closed(Game *g) { return !player_flag(g, F_necro_vault_open); }
static int can_descend(Game *g) { return player_flag(g, F_necro_vault_open); }
static int chip_here(Game *g) { return !player_flag(g, F_chip_taken); }

static void take_chip(Game *g) {
  if (player_flag(g, F_chip_taken)) return;
  if (!add_item(g, I_WATERCHIP, 1)) {
    ui_event("warn", "You have no room for the water chip.");
    return;
  }
  set_flag(g, F_chip_taken, 1);
  set_flag(g, F_mutants_awake, 1);
  advance_quest(g, Q_chip, 2);
  rep_add(g, REP_NECROPOLIS, -25);
  gain_xp(g, 500);
  ui_event("loot", "The water chip comes free of its housing. It is warm, and it hums.");
  const EnemyDef *group[] = { &E_MUTANT, &E_MUTANT };
  combat_start(g, group, 2, 6, chip_taken_hook);
}

static void go_chip(Game *g) {
  int chip = find_area(&loc_necropolis, "chip");
  enter_area(g, find_location("necropolis"), chip >= 0 ? chip : 0);
}

/* ------------------------------------------------------------------ Set */

static const char *set_start(Game *g) {
  if (player_flag(g, F_pump_fixed)) return "friendly";
  return "start";
}

static const DialogOption set_options[] = {
  { .label = "What happened to this place?", .next = "history" },
  { .label = "You need water. I can fix the pump.", .next = "pump" },
  { .label = "I need what is in your vault.", .next = "vault" },
  { .label = "Never mind.", .next = NULL },
};

static const DialogNode set_nodes[] = {
  {
    .id = "start",
    .text = "Set is the driest man you have ever met, and the most upright. \"Necropolis. "
            "The name was a joke the survivors made. It stopped being funny when the water "
            "stopped.\"",
    .options = set_options, .noptions = COUNT(set_options),
  },
  {
    .id = "history",
    .text = "\"The bombs did not kill us. The years did, slowly, and the water went bad, and "
            "then the vault below us was taken by things that were not born. We do not go "
            "down there anymore.\"",
    .options = set_options, .noptions = COUNT(set_options),
  },
  {
    .id = "pump",
    .quest_on_enter = QUEST_SET(Q_pump), .stage_on_enter = 1,
    .text = "\"The old pump house. Pre-war machinery, built to last, maintained by nobody for "
            "two hundred years. Fix it and the vault is open to you. I will even stop "
            "charging for the air.\"",
    .options = set_options, .noptions = COUNT(set_options),
  },
  {
    .id = "vault",
    .text = "\"Super mutants. Big, grey, and organised. They came from the south and they are "
            "not interested in negotiating. If you want the vault, you will have to go "
            "through them or around them.\"",
    .options = set_options, .noptions = COUNT(set_options),
  },
  {
    .id = "friendly",
    .text = "\"The pump runs. You are the first good news this city has had since before I "
            "was born. The vault is yours to enter. Try not to die in it.\"",
    .options = set_options, .noptions = COUNT(set_options),
  },
};

static const Npc set = {
  .id = "set", .name = "Set", .start = set_start, .nodes = set_nodes,
  .nnodes = COUNT(set_nodes),
};

/* ------------------------------------------------------------------ areas */

static const Exit exits_ruins[] = {
  { "Into the city", "north", "hall" },
};

static const Exit exits_hall[] = {
  { "Back to the ruins", "south", "ruins" },
  { "The pump house", "west", "pump" },
  { "Down to the vault", "down", "vault" },
};
static const char *const npcs_hall[] = { "set" };
static const Action actions_hall[] = {
  { "Ask Set where the mutants come from", NULL, ask_about_mutants },
};

static const Exit exits_pump[] = { { "Back to the hall", "east", "hall" } };
static const Action actions_pump[] = {
  { "Repair the water pump", pump_broken, fix_pump },
  { "Fill Martha's water sample", sample_here, fill_sample },
};

static const Exit exits_vault[] = { { "Back to the hall", "up", "hall" } };
static const Action actions_vault[] = {
  { "Fight the super mutants", vault_closed, fight_vault_mutants },
  { "Sneak past the super mutants", vault_closed, sneak_vault },
  { "Go down to the chip vault", can_descend, go_chip },
};

static const Exit exits_chip[] = { { "Back up", "up", "vault" } };
static const Action actions_chip[] = {
  { "Take the water chip", chip_here, take_chip },
};

static const Area necropolis_areas[] = {
  {
    .id = "ruins", .name = "Necropolis Ruins",
    .desc = "A city of bone-coloured concrete and sand. Windows stare like empty eye sockets. "
            "The air tastes of rust and old dust, and somewhere a pump is not running.",
    .exits = exits_ruins, .nexits = COUNT(exits_ruins),
    .worldmap = 1,
  },
  {
    .id = "hall", .name = "Ghoul Hall",
    .desc = "A pre-war lobby with the roof half gone. Ghouls sit in the shade of the pillars, "
            "watching you with eyes that have seen too much daylight. Set stands at the far "
            "end, waiting.",
    .exits = exits_hall, .nexits = COUNT(exits_hall),
    .npcs = npcs_hall, .nnpcs = COUNT(npcs_hall),
    .actions = actions_hall, .nactions = COUNT(actions_hall),
  },
  {
    .id = "pump", .name = "Pump House",
    .desc = "A cathedral of pipes and valves, most of them dead. One great pump sits in the "
            "middle of the room like a heart that has stopped.",
    .exits = exits_pump, .nexits = COUNT(exits_pump),
    .actions = actions_pump, .nactions = COUNT(actions_pump),
  },
  {
    .id = "vault", .name = "Necropolis Vault",
    .desc = "A vault atrium lit by emergency strips. The number on the wall is unreadable. "
            "Three super mutants are standing around a fire barrel, arguing.",
    .exits = exits_vault, .nexits = COUNT(exits_vault),
    .actions = actions_vault, .nactions = COUNT(actions_vault),
  },
  {
    .id = "chip", .name = "Water Chip Vault",
    .desc = "The purification room. Pipes, filters, and a palm-sized unit in a service "
            "housing, still lit after two hundred years. Something heavy is moving above you.",
    .exits = exits_chip, .nexits = COUNT(exits_chip),
    .actions = actions_chip, .nactions = COUNT(actions_chip),
  },
};

static const Npc *const necropolis_npcs[] = { &set };

const Location loc_necropolis = {
  .id = "necropolis", .name = "Necropolis", .travel_days = 3, .danger = 3,
  .entry = "ruins",
  .intro = "A dead city full of living dead, sitting on top of the water everybody needs.",
  .areas = necropolis_areas, .nareas = COUNT(necropolis_areas),
  .npcs = necropolis_npcs, .nnpcs = COUNT(necropolis_npcs),
};
