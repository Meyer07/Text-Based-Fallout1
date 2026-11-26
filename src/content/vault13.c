#include "content.h"
#include "ui.h"

#include <string.h>

static void install_chip(Game *g) {
  if (!has_item(g, I_WATERCHIP)) return;
  remove_item(g, I_WATERCHIP, 1);
  set_flag(g, F_chip_returned, 1);
  g->water_days = -1;
  advance_quest(g, Q_chip, 3);
  advance_quest(g, Q_master, 1);
  gain_xp(g, 500);
  ui_event("good", "The chip seats itself with a click. Below your feet, pumps begin to move "
                   "water for the first time in weeks.");
}

/* ------------------------------------------------------------------ actions */

static int locker_available(Game *g) { return !player_flag(g, F_locker_opened); }

static void open_locker(Game *g) {
  if (player_flag(g, F_locker_opened)) return;
  set_flag(g, F_locker_opened, 1);
  add_item(g, I_PISTOL10, 1);
  add_item(g, I_AMMO10, 36);
  add_item(g, I_STIMPAK, 3);
  add_item(g, I_LEATHERJACKET, 1);
  add_item(g, I_ROPE, 1);
  g->p.armor = I_LEATHERJACKET;
  g->p.caps += 50;
  ui_event("loot", "Inside: a 10mm pistol, 36 rounds, three stimpaks, a leather jacket, "
                   "a coil of rope, and a pouch of 50 caps.");
  ui_event("info", "You pull the leather jacket on over your vault suit.");
  gain_xp(g, 50);
}

static void step_outside(Game *g) {
  int cave = find_area(&loc_vault13, "cave");
  enter_area(g, find_location("vault13"), cave >= 0 ? cave : 0);
  ui_event("info", "The blast door grinds shut behind you. The wasteland is louder than "
                   "the recordings suggested.");
}

static int is_briefed(Game *g) { return player_flag(g, F_briefed); }

static void report_to_overseer(Game *g) { start_endgame(g); }

static int can_report(Game *g) { return player_flag(g, F_master_resolved); }

static int chip_in_hand(Game *g) { return has_item(g, I_WATERCHIP); }

static void install_from_door(Game *g) {
  install_chip(g);
  ui_event("info", "The Overseer will want to hear about this in person.");
}

/* ------------------------------------------------------------------ dialogue */

static const char *overseer_start(Game *g) {
  if (player_flag(g, F_master_resolved)) return "ending";
  if (player_flag(g, F_briefed)) return "after";
  return "start";
}

static const DialogOption overseer_start_options[] = {
  { "Outside? The door has not opened in generations.", "door", NULL, 0, 0, 0, 0, 0, 0, 0, 0, NULL },
  { "What exactly do you need?", "chip", NULL, 0, 0, 0, 0, 0, 0, 0, 0, NULL },
  { "Why me?", "why", NULL, 0, 0, 0, 0, 0, 0, 0, 0, NULL },
  { "I will do it.", "brief", NULL, 0, 0, 0, 0, 0, 0, 0, 0, NULL },
};

static const DialogOption overseer_after_options[] = {
  { "I have the water chip.", "installed", chip_in_hand, 0, 0, 0, 0, 0, 0, 0, 0, install_chip },
  { "About the chip.", "chip_help", NULL, 0, 0, 0, 0, 0, 0, 0, 0, NULL },
  { "What should I do next?", "next", NULL, 0, 0, 0, 0, 0, 0, 0, 0, NULL },
  { "I have to go.", NULL, NULL, 0, 0, 0, 0, 0, 0, 0, 0, NULL },
};

static const DialogOption overseer_installed_options[] = {
  { "What now?", "next", NULL, 0, 0, 0, 0, 0, 0, 0, 0, NULL },
};

static const DialogOption overseer_ending_options[] = {
  { "So that is it. Exile.", "exile", NULL, 0, 0, 0, 0, 0, 0, 0, 0, NULL },
  { "You are welcome, Overseer.", "exile", NULL, 0, 0, 0, 0, 0, 0, 0, 0, NULL },
};

static const DialogOption overseer_exile_options[] = {
  { "I understand.", NULL, NULL, 0, 0, 0, 0, 0, 0, 0, 0, start_endgame },
};

static const DialogNode overseer_nodes[] = {
  {
    .id = "start",
    .text = "The Overseer's office smells of filtered air and cold coffee. He does not look "
            "up from the terminal. \"You are late. The water purification system failed this "
            "morning. Our reserves will last one hundred and fifty days, give or take the "
            "optimism in the engineering report.\"",
    .options = overseer_start_options, .noptions = COUNT(overseer_start_options),
  },
  {
    .id = "door",
    .text = "\"The door was built to keep the world out. It can let one person through. "
            "Nobody will open it for you on the way back. You will have to be worth opening "
            "it for.\"",
    .options = overseer_start_options, .noptions = COUNT(overseer_start_options),
  },
  {
    .id = "chip",
    .text = "\"A water chip. Pre-war, palm-sized, half a kilogram. Other vaults were built. "
            "One of them may still have a spare. Start with the settlements south of here and "
            "work outward.\"",
    .options = overseer_start_options, .noptions = COUNT(overseer_start_options),
  },
  {
    .id = "why",
    .text = "\"Because you volunteered, and because the vault can spare you. I would rather "
            "send a hundred, but water is rationed and so is courage.\"",
    .options = overseer_start_options, .noptions = COUNT(overseer_start_options),
  },
  {
    .id = "brief",
    .flag_on_enter = FLAG_SET(F_briefed),
    .quest_on_enter = QUEST_SET(Q_chip), .stage_on_enter = 1,
    .text = "\"Then it is settled. Take what you need from the supply room. One hundred and "
            "fifty days, dweller. Do not make me count them alone.\"",
    .end = 1,
  },
  {
    .id = "after",
    .text = "\"You are still alive. The water situation manages that less well every day.\"",
    .options = overseer_after_options, .noptions = COUNT(overseer_after_options),
  },
  {
    .id = "chip_help",
    .text = "\"Other vaults. Military bases. Anywhere pre-war that might have stockpiled "
            "water purification equipment. A place called Necropolis keeps coming up in the "
            "old trade records, for what that is worth.\"",
    .options = overseer_after_options, .noptions = COUNT(overseer_after_options),
  },
  {
    .id = "next",
    .text = "\"Our taps working does not save the wasteland. There are things out there "
            "organizing, dweller. Find out what. Come back alive.\"",
    .options = overseer_after_options, .noptions = COUNT(overseer_after_options),
  },
  {
    .id = "installed",
    .text = "The Overseer watches the pressure gauge climb for a long time before he speaks. "
            "\"I did not expect that. You have bought this vault another generation.\"",
    .quest_on_enter = QUEST_SET(Q_master), .stage_on_enter = 1,
    .options = overseer_installed_options, .noptions = COUNT(overseer_installed_options),
  },
  {
    .id = "ending",
    .text = "\"So it is finished. The council has discussed what happens now, and the answer "
            "is not comfortable. A vault cannot risk another outsider, not even the one who "
            "saved it. You understand what I am saying.\"",
    .options = overseer_ending_options, .noptions = COUNT(overseer_ending_options),
  },
  {
    .id = "exile",
    .text = "\"You will always be welcome in the histories, dweller. Just not in the vault. "
            "The door opens in one hour. Take what you can carry.\"",
    .options = overseer_exile_options, .noptions = COUNT(overseer_exile_options),
  },
};

static const Npc overseer = {
  .id = "overseer", .name = "Overseer", .start = overseer_start,
  .nodes = overseer_nodes, .nnodes = COUNT(overseer_nodes),
};

static const DialogOption dweller_options[] = {
  { "It is true.", "true", NULL, 0, 0, 0, 0, 0, 20, 0, 0, NULL },
  { "Where did you hear that?", "rumour", NULL, 0, 0, 0, 0, 0, 0, 0, 0, NULL },
  { "Mind your business.", NULL, NULL, 0, 0, 0, 0, 0, 0, 0, 0, NULL },
};

static const DialogNode dweller_nodes[] = {
  {
    .id = "start",
    .text = "A young vault dweller in a blue jumpsuit is polishing the same stretch of wall "
            "with a rag. \"They say the door is going to open. They say somebody is going out. "
            "Is it true?\"",
    .options = dweller_options, .noptions = COUNT(dweller_options),
  },
  {
    .id = "true",
    .text = "\"Then bring us something back. Not a souvenir. Something that makes the water "
            "work.\"",
    .end = 1,
  },
  {
    .id = "rumour",
    .text = "\"The maintenance crew. They have been moving parts down to the pump room all "
            "morning and swearing in that way that means it is serious.\"",
    .options = dweller_options, .noptions = COUNT(dweller_options),
  },
};

static const Npc dweller = {
  .id = "dweller", .name = "Vault dweller", .nodes = dweller_nodes,
  .nnodes = COUNT(dweller_nodes),
  .present = NULL,
};

/* ------------------------------------------------------------------ areas */

static const Exit exits_living[] = {
  { "Overseer's office", "north", "overseer" },
  { "Supply room", "east", "storage" },
  { "Vault entrance", "down", "entrance" },
};
static const char *const npcs_living[] = { "dweller" };

static const Exit exits_overseer[] = { { "Back to the living quarters", "south", "living" } };
static const char *const npcs_overseer[] = { "overseer" };

static const Exit exits_storage[] = { { "Back to the living quarters", "west", "living" } };
static const Action actions_storage[] = {
  { "Open the emergency locker", locker_available, open_locker },
};

static const Exit exits_entrance[] = { { "Back to the living quarters", "up", "living" } };
static const Action actions_entrance[] = {
  { "Open the blast door and step outside", is_briefed, step_outside },
  { "Install the water chip in the vault controls", chip_in_hand, install_from_door },
  { "Report to the Overseer", can_report, report_to_overseer },
};

static const Exit exits_cave[] = { { "Back into the vault", "in", "entrance" } };

static const Area vault_areas[] = {
  {
    .id = "living", .name = "Living Quarters",
    .desc = "Steel bunks, a dead potted plant, and a mural of a green hillside that nobody "
            "alive has seen. The air recyclers hum in the key of institutional patience.",
    .exits = exits_living, .nexits = COUNT(exits_living),
    .npcs = npcs_living, .nnpcs = COUNT(npcs_living),
  },
  {
    .id = "overseer", .name = "Overseer's Office",
    .desc = "A desk, two chairs, and a wall of screens showing corridors you have known "
            "your whole life. One screen shows the vault door, closed.",
    .exits = exits_overseer, .nexits = COUNT(exits_overseer),
    .npcs = npcs_overseer, .nnpcs = COUNT(npcs_overseer),
  },
  {
    .id = "storage", .name = "Supply Room",
    .desc = "Shelves of labelled boxes, most of them empty. A steel locker in the corner is "
            "stencilled EMERGENCY USE ONLY in letters someone has tried to scrape off.",
    .exits = exits_storage, .nexits = COUNT(exits_storage),
    .actions = actions_storage, .nactions = COUNT(actions_storage),
  },
  {
    .id = "entrance", .name = "Vault Entrance",
    .desc = "The blast door dominates the room, a circle of brushed steel wider than a "
            "caravan. Warning lights count down to nothing in particular.",
    .exits = exits_entrance, .nexits = COUNT(exits_entrance),
    .actions = actions_entrance, .nactions = COUNT(actions_entrance),
  },
  {
    .id = "cave", .name = "Vault 13 Cave",
    .desc = "The cave mouth opens onto a brown horizon. Wind moves dust across the rock in "
            "slow rivers. Somewhere out there is a water chip with your name on it, or a "
            "place to die.",
    .exits = exits_cave, .nexits = COUNT(exits_cave),
    .worldmap = 1,
  },
};

static const Npc *const vault_npcs[] = { &overseer, &dweller };

const Location loc_vault13 = {
  .id = "vault13", .name = "Vault 13", .travel_days = 1, .danger = 0,
  .entry = "living",
  .intro = "Home. A hole in the ground with good plumbing, for now.",
  .areas = vault_areas, .nareas = COUNT(vault_areas),
  .npcs = vault_npcs, .nnpcs = COUNT(vault_npcs),
};
