#include "content.h"
#include "ui.h"

static void cult_won(Game *g) {
  set_flag(g, F_cathedral_entered, 1);
  gain_xp(g, 250);
  ui_event("good", "The courtyard is clear. Inside the Cathedral, something begins to sing.");
}

static void fight_cultists(Game *g) {
  const EnemyDef *group[] = { &E_CULTIST, &E_CULTIST, &E_CULTIST };
  combat_start(g, group, 3, 6, cult_won);
}

static void take_robe(Game *g) {
  if (add_item(g, I_ROBES, 1))
    ui_event("loot", "You take a plain grey robe from the line. It smells of incense and "
                     "somebody else's laundry.");
}

static void walk_in_robes(Game *g) {
  set_flag(g, F_cathedral_entered, 1);
  set_flag(g, F_cult_robes, 1);
  gain_xp(g, 150);
  ui_event("info", "Nobody looks twice at a robe. You keep your eyes down and your hands "
                   "inside the sleeves.");
}

static int not_inside(Game *g) { return !player_flag(g, F_cathedral_entered); }
static int has_robes(Game *g) { return has_item(g, I_ROBES); }
static int no_robes(Game *g) { return !has_item(g, I_ROBES) && !player_flag(g, F_cathedral_entered); }
static int nightkin_here(Game *g) { return !player_flag(g, F_nightkin_dead); }
static int master_present(Game *g) {
  return !player_flag(g, F_master_dead) && !player_flag(g, F_master_convinced)
         && !player_flag(g, F_master_joined);
}

static void basement_won(Game *g) {
  set_flag(g, F_cathedral_entered, 1);
  set_flag(g, F_nightkin_dead, 1);
  gain_xp(g, 400);
  ui_event("good", "The nightkin fall. The stairs continue down, into warm wet air.");
}

static void fight_nightkin(Game *g) {
  const EnemyDef *group[] = { &E_NIGHTKIN, &E_NIGHTKIN };
  combat_start(g, group, 2, 5, basement_won);
}

static void go_master(Game *g) {
  int master = find_area(&loc_cathedral, "master");
  enter_area(g, find_location("cathedral"), master >= 0 ? master : 0);
}

/* ------------------------------------------------------------------ endings */

static void join_master(Game *g) {
  if (player_flag(g, F_master_joined)) return;
  set_flag(g, F_master_joined, 1);
  set_flag(g, F_master_resolved, 1);
  set_flag(g, F_cathedral_destroyed, 1);
  advance_quest(g, Q_master, 3);
  g->game_over = OVER_JOINED_MASTER;
}

static void convince_master(Game *g) {
  set_flag(g, F_master_convinced, 1);
  set_flag(g, F_master_resolved, 1);
  set_flag(g, F_cathedral_destroyed, 1);
  advance_quest(g, Q_master, 3);
  karma_add(g, 40);
  gain_xp(g, 1000);
  ui_event("good", "The Master reads the Mariposa logs twice. The second time, his hands are "
                   "shaking. He tells you to leave, and then he tells everyone else.");
}

static void master_won(Game *g) {
  set_flag(g, F_master_dead, 1);
  set_flag(g, F_master_resolved, 1);
  set_flag(g, F_cathedral_destroyed, 1);
  advance_quest(g, Q_master, 3);
  karma_add(g, 20);
  gain_xp(g, 1000);
  ui_event("good", "The Master comes apart in a way that has nothing human left in it. The "
                   "Cathedral begins to settle around you.");
}

static void fight_master(Game *g) {
  const EnemyDef *group[] = { &E_MASTER, &E_NIGHTKIN, &E_NIGHTKIN };
  combat_start(g, group, 3, 6, master_won);
}

/* The Mariposa records are the argument; Vree's analysis of them is the better one. */
static int can_convince(Game *g) {
  if (!player_flag(g, F_fev_disk_taken) && !player_flag(g, F_fev_analyzed)) return 0;
  int speech = skill_value(&g->p, SK_SPEECH);
  if (player_flag(g, F_fev_analyzed)) speech += 25;
  return speech >= 70;
}

/* ------------------------------------------------------------------ Master dialogue */

static const DialogOption master_start_options[] = {
  { .label = "Join you.", .next = "join" },
  { .label = "Read this. It is from Mariposa.", .next = "convinced", .avail = can_convince,
    .extra = convince_master },
  { .label = "You are a monster. (Attack)", .next = NULL, .extra = fight_master },
  { .label = "I am leaving.", .next = NULL },
};

static const DialogOption master_join_options[] = {
  { .label = "Yes. Make me something better.", .next = "joined", .extra = join_master },
  { .label = "No. Not yet.", .next = NULL },
};

static const DialogNode master_nodes[] = {
  {
    .id = "start",
    .text = "The thing in the tank speaks without moving its mouth. Cable and flesh run from "
            "its body into the Cathedral's walls. \"You have come a long way to stand in "
            "front of me. I know what you are: a vault dweller with a gun and a cause. I was "
            "like you once. Then I understood.\"",
    .options = master_start_options, .noptions = COUNT(master_start_options),
  },
  {
    .id = "join",
    .text = "\"The world above is finished. What remains is clay. I can make you into "
            "something that will outlive it. There is no shame in becoming the future.\"",
    .options = master_join_options, .noptions = COUNT(master_join_options),
  },
  {
    .id = "joined",
    .text = "The fluid is warm. The cables find the back of your neck with something like "
            "tenderness. The last human thought you have is that Vault 13 will be opening its "
            "door soon.",
    .end = 1,
  },
  {
    .id = "convinced",
    .text = "\"These are my own records. The vats, the failures, the children who did not "
            "survive the dipping. I wrote them. I told myself the arithmetic was kinder than "
            "it looks.\" The cables go slack. \"Leave. Take the others. Let me look at the "
            "arithmetic a while longer.\"",
    .end = 1,
  },
};

static const Npc master = {
  .id = "master", .name = "The Master", .nodes = master_nodes,
  .nnodes = COUNT(master_nodes), .present = master_present,
};

/* ------------------------------------------------------------------ Jules */

static int jules_present(Game *g) { return !player_flag(g, F_jules_found); }

static void free_jules(Game *g) {
  if (!skill_check(&g->p, SK_SPEECH, -5)) return;
  set_flag(g, F_jules_found, 1);
  advance_quest(g, Q_follower, 2);
  rep_add(g, REP_FOLLOWERS, 5);
  karma_add(g, 10);
  gain_xp(g, 150);
  ui_event("good", "Jules blinks at the ceiling, then at his hands, then at you. \"I have been "
                   "here three weeks,\" he says, in the voice of a man surfacing. \"I think I "
                   "was going to stay.\"");
}

static const char *jules_out(Game *g) {
  if (player_flag(g, F_jules_found))
    return "You walk Jules out through the dormitory, past the singing, and neither of you "
           "looks at the door to the basement. He does not stop shaking until the gate.";
  return "\"The Master loves me,\" Jules says, and the smile does not move. \"You should stay "
         "for the singing. It makes everything quiet.\" The moment closes like a door.";
}

static const DialogOption jules_options[] = {
  { .label = "What did they do to you?", .next = "what" },
  { .label = "Jules. Nicole sent me. Come home.", .next = "out", .extra = free_jules },
  { .label = "I will leave you alone.", .next = NULL },
};

static const DialogNode jules_nodes[] = {
  {
    .id = "start",
    .text = "A young man in grey robes sits on a cot with his hands folded, smiling at "
            "nothing. He looks up when you enter, and the smile widens by exactly the wrong "
            "amount. \"Welcome. The Master loves you already.\"",
    .options = jules_options, .noptions = COUNT(jules_options),
  },
  {
    .id = "what",
    .text = "\"They fed me. They sang. On the third day a man with too many eyes looked at "
            "me and I understood that everything I had been afraid of was very small.\" His "
            "hands do not move. \"You could understand it too.\"",
    .options = jules_options, .noptions = COUNT(jules_options),
  },
  {
    .id = "out",
    .dyn = jules_out,
    .end = 1,
  },
};

static const Npc jules = {
  .id = "jules", .name = "Jules", .nodes = jules_nodes, .nnodes = COUNT(jules_nodes),
  .present = jules_present,
};

/* ------------------------------------------------------------------ preacher */

static const DialogOption preacher_options[] = {
  { .label = "What is this place?", .next = "place" },
  { .label = "Where is the Master?", .next = "where" },
  { .label = "I should go.", .next = NULL },
};

static const DialogNode preacher_nodes[] = {
  {
    .id = "start",
    .text = "A robed man with a shaved head smiles at you with genuine warmth. \"Welcome. "
            "The Cathedral takes in everyone. The Master loves you already.\"",
    .options = preacher_options, .noptions = COUNT(preacher_options),
  },
  {
    .id = "place",
    .text = "\"A place of becoming. Above, we feed the hungry and shelter the lost. Below, we "
            "do the harder work, the work that makes the wasteland unnecessary.\"",
    .options = preacher_options, .noptions = COUNT(preacher_options),
  },
  {
    .id = "where",
    .text = "\"Down. Through the basement, past the guards who do not need to be told that "
            "you are coming. He sees everyone who arrives. He is very old and very patient.\"",
    .options = preacher_options, .noptions = COUNT(preacher_options),
  },
};

static const Npc preacher = {
  .id = "preacher", .name = "Cathedral preacher", .nodes = preacher_nodes,
  .nnodes = COUNT(preacher_nodes),
};

/* ------------------------------------------------------------------ areas */

static const Exit exits_courtyard[] = { { "Enter the Cathedral", "north", "nave" } };
static const Action actions_courtyard[] = {
  { "Fight the cultists", not_inside, fight_cultists },
  { "Take a robe from the drying line", no_robes, take_robe },
  { "Walk in wearing robes", has_robes, walk_in_robes },
};

static const Exit exits_nave[] = {
  { "Back to the courtyard", "south", "courtyard" },
  { "Down to the basement", "down", "basement" },
  { "The dormitories", "west", "dormitory" },
};
static const char *const npcs_nave[] = { "preacher" };

static const Exit exits_basement[] = { { "Back up to the nave", "up", "nave" } };
static const Action actions_basement[] = {
  { "Fight the nightkin", nightkin_here, fight_nightkin },
  { "Go down to the Master", NULL, go_master },
};

static const Exit exits_master[] = { { "Back to the basement", "up", "basement" } };
static const char *const npcs_master[] = { "master" };

static const Exit exits_dormitory[] = { { "Back to the nave", "east", "nave" } };
static const char *const npcs_dormitory[] = { "jules" };

static const Area cathedral_areas[] = {
  {
    .id = "courtyard", .name = "Cathedral Courtyard",
    .desc = "A pre-war church with a new coat of paint and a wall around it. Robed figures "
            "move between tents. A guard at the door watches you with a smile that never "
            "reaches his eyes.",
    .exits = exits_courtyard, .nexits = COUNT(exits_courtyard),
    .actions = actions_courtyard, .nactions = COUNT(actions_courtyard),
    .worldmap = 1,
  },
  {
    .id = "nave", .name = "The Nave",
    .desc = "Rows of benches, a pulpit, and a ceiling painted with a sun that has too many "
            "arms. The air is warm and smells of incense and something wetter underneath.",
    .exits = exits_nave, .nexits = COUNT(exits_nave),
    .npcs = npcs_nave, .nnpcs = COUNT(npcs_nave),
  },
  {
    .id = "basement", .name = "Cathedral Basement",
    .desc = "A service corridor that has been dug out and widened. Cables run along the floor "
            "toward a door that is much older than the Cathedral.",
    .exits = exits_basement, .nexits = COUNT(exits_basement),
    .actions = actions_basement, .nactions = COUNT(actions_basement),
  },
  {
    .id = "master", .name = "The Master's Chamber",
    .desc = "A flooded vault, lit green. Tanks line the walls. At the far end, something that "
            "used to be a man floats in a web of cables and looks at you with too many eyes.",
    .exits = exits_master, .nexits = COUNT(exits_master),
    .npcs = npcs_master, .nnpcs = COUNT(npcs_master),
  },
  {
    .id = "dormitory", .name = "Pilgrims' Dormitory",
    .desc = "Rows of iron cots under a low ceiling, each with a folded grey robe and a cup "
            "of water. Somebody is humming in the next room, always just out of step.",
    .exits = exits_dormitory, .nexits = COUNT(exits_dormitory),
    .npcs = npcs_dormitory, .nnpcs = COUNT(npcs_dormitory),
  },
};

static const Npc *const cathedral_npcs[] = { &preacher, &master, &jules };

const Location loc_cathedral = {
  .id = "cathedral", .name = "The Cathedral", .travel_days = 4, .danger = 4,
  .entry = "courtyard",
  .intro = "A church with a congregation that does not ask questions and a basement that "
           "answers them.",
  .areas = cathedral_areas, .nareas = COUNT(cathedral_areas),
  .npcs = cathedral_npcs, .nnpcs = COUNT(cathedral_npcs),
};
