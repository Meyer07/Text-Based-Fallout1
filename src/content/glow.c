#include "content.h"
#include "ui.h"

/* The Glow: the crater the Brotherhood sends its hopefuls into. Nothing lives
   here, but the annex at the bottom still has power and the desert still has
   the war in it. */

#define GLOW_BASE_RADS 20
#define GLOW_DOSE_STEP 10
#define GLOW_MAX_RADS 60

/* Each descent stirs up more of the crater than the last. */
int glow_descent_rads(const Game *g) {
  int trips = g->glow_trips;
  if (trips < 0) trips = 0;
  int dose = GLOW_BASE_RADS + GLOW_DOSE_STEP * trips;
  return dose > GLOW_MAX_RADS ? GLOW_MAX_RADS : dose;
}

static void climb_down(Game *g) {
  if (!has_item(g, I_ROPE)) {
    ui_event("warn", "The crater wall is sheer for thirty metres. You need a rope.");
    return;
  }

  int dose = glow_descent_rads(g);
  Derived d;
  derived_stats(&g->p, &d);
  int expected = dose * (100 - d.rad_resist) / 100;
  if (expected < 1) expected = 1;

  ui_blank();
  ui_text("The wall below is fused glass and rebar, and the air coming up out of it is warm.");
  ui_say("The descent would put about %d rads into you. You are carrying %d already.",
         expected, g->p.rads);
  if (g->p.chem_rad_resist > 0)
    ui_text("Rad-X is still in your blood, taking the worst of it off.");
  else
    ui_text("There is no Rad-X in your blood. The crater gets hotter with every descent, and "
            "nothing down there is worth what it does to you.");
  ui_blank();
  ui_menu_item(1, "Climb down anyway");
  ui_menu_item(2, "Stay on the rim");
  if (ui_ask_number("> ", 2) != 1) {
    ui_event("info", "You leave the crater to its warmth.");
    return;
  }

  chem_apply_rads(g, dose);
  g->glow_trips++;
  int annex = find_area(&loc_glow, "annex");
  enter_area(g, find_location("glow"), annex >= 0 ? annex : 0);
  ui_event("warn", "Halfway down, your dosimeter starts to chatter. The rock is warm through "
                   "your boots.");
}

static int readout_here(Game *g) { return !player_flag(g, F_glow_disk_taken); }

static void take_readout(Game *g) {
  if (player_flag(g, F_glow_disk_taken)) return;
  if (!add_item(g, I_GLOWDISK, 1)) {
    ui_event("warn", "You have no room for the readout.");
    return;
  }
  set_flag(g, F_glow_disk_taken, 1);
  advance_quest(g, Q_glow, 2);
  gain_xp(g, 300);
  ui_event("loot", "The terminal gives up a sealed technical readout: a pre-war plasma program, "
                   "annotated in a hand that stopped mid-sentence. The Brotherhood will want "
                   "this.");
}

static const Action actions_rim[] = {
  { "Climb down into the crater", NULL, climb_down },
};

static const Exit exits_annex[] = { { "Climb back to the rim", "up", "rim" } };
static const Action actions_annex[] = {
  { "Take the technical readout", readout_here, take_readout },
};

static const Area glow_areas[] = {
  {
    .id = "rim", .name = "Crater Rim",
    .desc = "A hole in the desert a hundred metres wide, its sides fused to glass. Heat comes "
            "up out of it in slow waves, and the air tastes of copper. Below, something "
            "pre-war still has its lights on.",
    .actions = actions_rim, .nactions = COUNT(actions_rim),
    .worldmap = 1,
  },
  {
    .id = "annex", .name = "Research Annex",
    .desc = "A pre-war laboratory sheared open by the blast, lit by emergency strips that have "
            "not been switched off in a lifetime. Desks, tape reels, and a terminal still "
            "asking for input. Your skin prickles all the way down your arms.",
    .exits = exits_annex, .nexits = COUNT(exits_annex),
    .actions = actions_annex, .nactions = COUNT(actions_annex),
  },
};

const Location loc_glow = {
  .id = "glow", .name = "The Glow", .travel_days = 4, .danger = 3,
  .entry = "rim",
  .intro = "A crater the war left behind, and never quite finished with.",
  .areas = glow_areas, .nareas = COUNT(glow_areas),
  .npcs = NULL, .nnpcs = 0,
};
