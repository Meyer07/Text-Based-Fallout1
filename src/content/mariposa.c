#include "content.h"
#include "ui.h"

static void guards_cleared(Game *g) {
  if (player_flag(g, F_mariposa_entered)) return;
  set_flag(g, F_mariposa_entered, 1);
  gain_xp(g, 300);
  ui_event("good", "The entrance is clear. The base breathes through its vents around you.");
}

static void fight_guards(Game *g) {
  const EnemyDef *group[] = { &E_MUTANT, &E_MUTANT };
  combat_start(g, group, 2, 7, guards_cleared);
}

static void sneak_in(Game *g) {
  if (skill_check(&g->p, SK_SNEAK, -15)) {
    set_flag(g, F_mariposa_entered, 1);
    gain_xp(g, 250);
    ui_event("good", "You follow a maintenance crawlway past the guards and come out in the "
                     "dark behind them.");
  } else {
    ui_event("bad", "A boot scrapes concrete. A mutant turns, and then another.");
    const EnemyDef *group[] = { &E_MUTANT, &E_MUTANT };
    combat_start(g, group, 2, 6, guards_cleared);
  }
}

static int base_closed(Game *g) { return !player_flag(g, F_mariposa_entered); }
static int base_open(Game *g) { return player_flag(g, F_mariposa_entered); }
static int base_intact(Game *g) { return !player_flag(g, F_mariposa_destroyed); }

static void go_entrance(Game *g) {
  int entrance = find_area(&loc_mariposa, "entrance");
  enter_area(g, find_location("mariposa"), entrance >= 0 ? entrance : 0);
}

static void go_surface(Game *g) {
  int surface = find_area(&loc_mariposa, "surface");
  enter_area(g, find_location("mariposa"), surface >= 0 ? surface : 0);
}

static void go_command(Game *g) {
  int command = find_area(&loc_mariposa, "command");
  enter_area(g, find_location("mariposa"), command >= 0 ? command : 0);
}

static void go_vats(Game *g) {
  int vats = find_area(&loc_mariposa, "vats");
  enter_area(g, find_location("mariposa"), vats >= 0 ? vats : 0);
}

static void read_base_terminal(Game *g) {
  set_flag(g, F_mariposa_known, 1);
  set_flag(g, F_vats_seen, 1);
  set_flag(g, F_cathedral_known, 1);
  g->discovered[find_location("cathedral")] = 1;
  g->discovered[find_location("boneyard")] = 1;
  advance_quest(g, Q_master, 2);
  gain_xp(g, 300);
  ui_event("good", "The command terminal is a museum of pre-war procedure. Buried in it: a "
                   "transfer order. The FEV research was moved to a Cathedral, east of the "
                   "Boneyard.");
}

static void blow_base(Game *g) {
  if (player_flag(g, F_mariposa_destroyed)) return;
  if (!skill_check(&g->p, SK_SCIENCE, -20)) {
    ui_event("bad", "The reactor safeties refuse the command. Somewhere, an alarm begins to "
                    "count something.");
    return;
  }
  set_flag(g, F_mariposa_destroyed, 1);
  set_flag(g, F_vats_seen, 1);
  gain_xp(g, 800);
  ui_event("good", "You route the coolant back through the reactor and run. Behind you the "
                   "corridor lights go out in banks, and the floor begins to hum through your "
                   "boots.");
  go_surface(g);
  ui_event("warn", "The blast doors fold inward with a sound you feel in your teeth. By the "
                   "time the dust settles, Mariposa is a crater, and the FEV vats are steam "
                   "and scrap.");
}

static const char *surface_desc(Game *g) {
  if (player_flag(g, F_mariposa_destroyed))
    return "A crater four hundred metres across, still warm, with the bunker's blast doors "
           "folded up out of the sand like a broken lid. Nothing inside survived the reactor, "
           "and nothing inside is coming out.";
  return "A concrete bunker half swallowed by sand, ringed with wire and warning signs in "
         "three languages. The blast doors are open, and the guards are not hiding.";
}

static int terminal_open(Game *g) { return !player_flag(g, F_mariposa_known) || !player_flag(g, F_cathedral_known); }
static int destruct_possible(Game *g) { return !player_flag(g, F_mariposa_destroyed); }

static void enter_vats(Game *g) {
  set_flag(g, F_vats_seen, 1);
  chem_apply_rads(g, 20);
  ui_event("warn", "The air in the vat chamber is warm and tastes of metal. Your Geiger "
                   "counter clicks faster.");
}

static void take_fev(Game *g) {
  if (player_flag(g, F_fev_disk_taken)) return;
  if (!add_item(g, I_HOLO_FEV, 1)) {
    ui_event("warn", "You have no room for the holodisk.");
    return;
  }
  set_flag(g, F_fev_disk_taken, 1);
  set_flag(g, F_vats_seen, 1);
  advance_quest(g, Q_bos, 1);
  rep_add(g, REP_BOS, 10);
  gain_xp(g, 400);
  ui_event("loot", "You pull a research holodisk from the terminal beside the vats. The "
                   "tanks behind you are full of shapes that are almost people.");
}

static int fev_here(Game *g) { return !player_flag(g, F_fev_disk_taken); }

/* ------------------------------------------------------------------ detention level */

static int wardens_here(Game *g) { return !player_flag(g, F_cells_clear); }
static int prisoners_here(Game *g) {
  return player_flag(g, F_cells_clear) && !player_flag(g, F_patrol_found);
}

static void cells_won(Game *g) {
  if (player_flag(g, F_cells_clear)) return;
  set_flag(g, F_cells_clear, 1);
  gain_xp(g, 200);
  ui_event("good", "The wardens are down. In the cells, somebody starts to shout, and then "
                   "somebody else tells them to be quiet.");
}

static void fight_wardens(Game *g) {
  const EnemyDef *group[] = { &E_MUTANT, &E_MUTANT };
  combat_start(g, group, 2, 6, cells_won);
}

static void free_prisoners(Game *g) {
  if (player_flag(g, F_patrol_found)) return;
  set_flag(g, F_patrol_found, 1);
  advance_quest(g, Q_patrol, 2);
  rep_add(g, REP_BOS, 10);
  karma_add(g, 20);
  gain_xp(g, 200);
  ui_event("good", "The cell doors are not locked, only chained. Three wastelanders and a "
                   "Brotherhood knight walk out into the corridor and do not look back. In the "
                   "last cell, Knight Varus is past helping. You take the patrol's holotags.");
  if (!add_item(g, I_PATROLTAGS, 1)) {
    if (g->ndropped < MAX_DROPPED) {
      g->dropped[g->ndropped].loc = g->loc;
      g->dropped[g->ndropped].area = g->area;
      g->dropped[g->ndropped].item = I_PATROLTAGS;
      g->ndropped++;
      ui_event("info", "Your pack is full. You leave the holotags on the cell floor.");
    } else {
      ui_event("warn", "You have no room for the holotags.");
    }
  }
}

/* ------------------------------------------------------------------ areas */

/* One way in, and it shuts for good once the reactor goes. */
static const Action actions_surface[] = {
  { "Approach the base", base_intact, go_entrance },
};

static const Exit exits_entrance[] = {
  { "Back outside", "south", "surface" },
  { "The detention level", "down", "cells" },
};
static const Action actions_entrance[] = {
  { "Fight the mutant guards", base_closed, fight_guards },
  { "Sneak through the service tunnels", base_closed, sneak_in },
  { "Enter the command center", base_open, go_command },
  { "Enter the FEV chamber", base_open, go_vats },
};

static const Exit exits_command[] = { { "Back to the entrance", "south", "entrance" } };
static const Action actions_command[] = {
  { "Read the command terminal", terminal_open, read_base_terminal },
  { "Rig the reactor to blow", destruct_possible, blow_base },
};

static const Exit exits_vats[] = { { "Back to the entrance", "south", "entrance" } };
static const Action actions_vats[] = {
  { "Step into the vat chamber", fev_here, enter_vats },
  { "Take the FEV research holodisk", fev_here, take_fev },
};

static const Exit exits_cells[] = { { "Back to the entrance", "up", "entrance" } };
static const Action actions_cells[] = {
  { "Fight the mutant wardens", wardens_here, fight_wardens },
  { "Free the prisoners", prisoners_here, free_prisoners },
};

static const Area mariposa_areas[] = {
  {
    .id = "surface", .name = "Mariposa Surface",
    .desc = "A concrete bunker half swallowed by sand, ringed with wire and warning signs in "
            "three languages. The blast doors are open, and the guards are not hiding.",
    .dyn_desc = surface_desc,
    .actions = actions_surface, .nactions = COUNT(actions_surface),
    .worldmap = 1,
  },
  {
    .id = "entrance", .name = "Mariposa Entrance",
    .desc = "A loading bay lit by emergency strips. Super mutants move between crates with "
            "the unhurried confidence of people who own the place.",
    .exits = exits_entrance, .nexits = COUNT(exits_entrance),
    .actions = actions_entrance, .nactions = COUNT(actions_entrance),
  },
  {
    .id = "command", .name = "Command Center",
    .desc = "A pre-war operations room, maps still pinned to the walls. One terminal still "
            "works, its screen the colour of old teeth.",
    .exits = exits_command, .nexits = COUNT(exits_command),
    .actions = actions_command, .nactions = COUNT(actions_command),
  },
  {
    .id = "vats", .name = "FEV Chamber",
    .desc = "Cathedral-sized tanks of green fluid, lit from below. Shapes drift inside them. "
            "On the wall, a slogan in peeling paint: FOR THE FUTURE OF HUMANITY.",
    .exits = exits_vats, .nexits = COUNT(exits_vats),
    .actions = actions_vats, .nactions = COUNT(actions_vats),
  },
  {
    .id = "cells", .name = "Detention Level",
    .desc = "A row of chain-link cells under flickering strips. The floor is clean in the "
            "way that rooms are clean when somebody hoses them down. Not everyone in the "
            "cells is a prisoner by choice.",
    .exits = exits_cells, .nexits = COUNT(exits_cells),
    .actions = actions_cells, .nactions = COUNT(actions_cells),
  },
};

const Location loc_mariposa = {
  .id = "mariposa", .name = "Mariposa Military Base", .travel_days = 4, .danger = 4,
  .entry = "surface",
  .intro = "A pre-war military base that never stopped making soldiers.",
  .areas = mariposa_areas, .nareas = COUNT(mariposa_areas),
  .npcs = NULL, .nnpcs = 0,
};
