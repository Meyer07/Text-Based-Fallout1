#include "content.h"
#include "ui.h"

static void reveal_cathedral(Game *g) {
  int index = find_location("cathedral");
  if (index >= 0) g->discovered[index] = 1;
  set_flag(g, F_master_known, 1);
}

/* ------------------------------------------------------------------ combat hooks */

static void deathclaw_won(Game *g) {
  if (player_flag(g, F_deathclaw_dead)) return;
  set_flag(g, F_deathclaw_dead, 1);
  g->p.caps += 200;
  rep_add(g, REP_HUB, 20);
  karma_add(g, 10);
  gain_xp(g, 400);
  ui_event("good", "The deathclaw folds in on itself. In the back of the cave: bones, "
                   "caravan crates, and a strongbox with 200 caps in it.");
}

static void decker_won(Game *g) {
  if (player_flag(g, F_decker_dead)) return;
  set_flag(g, F_decker_dead, 1);
  gain_xp(g, 300);
  ui_event("good", "The Maltese Falcon goes quiet. The card players leave without collecting "
                   "their winnings.");
}

/* ------------------------------------------------------------------ actions */

static void fight_deathclaw(Game *g) {
  const EnemyDef *group[] = { &E_DEATHCLAW };
  combat_start(g, group, 1, 5, deathclaw_won);
}

static int deathclaw_here(Game *g) { return !player_flag(g, F_deathclaw_dead); }

static void fight_decker(Game *g) {
  const EnemyDef *group[] = { &E_DECKER, &E_GANGSTER, &E_GANGSTER };
  combat_start(g, group, 3, 5, decker_won);
}

static void hire_water(Game *g) {
  int price = 500;
  if (skill_value(&g->p, SK_BARTER) >= 60) price = 400;
  if (skill_value(&g->p, SK_BARTER) >= 80) price = 300;
  if (g->p.caps < price) {
    ui_event("warn", "The Water Merchants want %d caps, and you do not have them.", price);
    return;
  }
  g->p.caps -= price;
  g->water_days += 100;
  set_flag(g, F_water_deal, 1);
  advance_quest(g, Q_chip, 2);
  g->discovered[find_location("necropolis")] = 1;
  rep_add(g, REP_HUB, 10);
  gain_xp(g, 200);
  ui_event("good", "The Water Merchants sign the contract. A tanker caravan will reach "
                   "Vault 13 within the month: one hundred extra days of water.");
  ui_event("info", "They also tell you where their water comes from: a vault beneath "
                   "Necropolis.");
}

static int water_deal_available(Game *g) {
  return !player_flag(g, F_water_deal) && !player_flag(g, F_chip_returned)
         && g->p.caps >= 300;
}

static int sample_job_available(Game *g) {
  return !player_flag(g, F_sample_quest) && !player_flag(g, F_sample_returned)
         && !has_item(g, I_SAMPLE) && inv_has_room(g);
}
static int sample_return_available(Game *g) {
  return has_item(g, I_SAMPLE) && player_flag(g, F_sample_filled)
         && !player_flag(g, F_sample_returned);
}

static int necklace_here(Game *g) {
  return !player_flag(g, F_necklace_taken) && !player_flag(g, F_necklace_returned);
}

static void steal_necklace(Game *g) {
  int chance = skill_value(&g->p, SK_STEAL) + 5;
  if (chance < 5) chance = 5;
  if (chance > 90) chance = 90;
  if (dice_roll(100) <= chance && add_item(g, I_NECKLACE, 1)) {
    set_flag(g, F_necklace_taken, 1);
    karma_add(g, -10);
    gain_xp(g, 100);
    ui_event("good", "You come away with a silver necklace and a merchant who will never "
                     "trust a stranger again.");
  } else {
    ui_event("bad", "The merchant's hand closes on your wrist. You leave without the necklace "
                    "and with a new enemy.");
  }
}

static void shop_jake(Game *g) { shop_open(g, &SHOP_JAKE); }

static void sample_delivered(Game *g) {
  rep_add(g, REP_HUB, 10);
  karma_add(g, -10);
}

static void jake_paid(Game *g) { rep_add(g, REP_HUB, 10); }

static int necklace_ready(Game *g) {
  return has_item(g, I_NECKLACE) && !player_flag(g, F_necklace_returned);
}

/* ------------------------------------------------------------------ Water Merchant */

static const DialogOption watermerchant_options[] = {
  { .label = "I need water for a vault.", .next = "deal" },
  { .label = "Where does the water come from?", .next = "source" },
  { .label = "I could use some work.", .next = "sample_job",
    .avail = sample_job_available, .give_item = ITEM_GIVE(I_SAMPLE) },
  { .label = "Here is your water sample.", .next = "sample_done",
    .avail = sample_return_available, .take_item = ITEM_TAKE(I_SAMPLE),
    .set_flag = FLAG_SET(F_sample_returned), .advance_quest = QUEST_SET(Q_sample),
    .stage = 3, .caps = 250, .xp = 200, .extra = sample_delivered },
  { .label = "Goodbye.", .next = NULL },
};

static const DialogNode watermerchant_nodes[] = {
  {
    .id = "start",
    .text = "A woman in a clean coat stands in front of a wall of pipes and pressure gauges. "
            "\"Martha, Water Merchants. We sell water, we deliver water, and we do not ask "
            "what you do with it.\"",
    .options = watermerchant_options, .noptions = COUNT(watermerchant_options),
  },
  {
    .id = "deal",
    .text = "\"A vault, is it? We can run a tanker caravan to a vault door for the right "
            "price. Five hundred caps, and your people get a hundred more days. Less if you "
            "can haggle like a professional.\"",
    .end = 1,
  },
  {
    .id = "source",
    .text = "\"There is a working vault under Necropolis. The ghouls there never fixed the "
            "pump, so we pump it for them and take a cut. They do not complain. They are too "
            "thirsty to complain.\"",
    .options = watermerchant_options, .noptions = COUNT(watermerchant_options),
  },
  {
    .id = "sample_job",
    .flag_on_enter = FLAG_SET(F_sample_quest),
    .quest_on_enter = QUEST_SET(Q_sample), .stage_on_enter = 1,
    .text = "Martha takes a sealed vial from a drawer and puts it in your hand. \"Fill this "
            "from the Necropolis vault. I want to know what the ghouls are drinking, and I "
            "want it in writing before the next contract starts. Two hundred and fifty caps.\"",
    .end = 1,
  },
  {
    .id = "sample_done",
    .text = "Martha holds the vial up to the light and smiles without warmth. \"Nothing in "
            "here should be alive. Good. That is leverage.\" She counts out the caps.",
    .end = 1,
  },
};

static const Npc watermerchant = {
  .id = "martha", .name = "Martha", .nodes = watermerchant_nodes,
  .nnodes = COUNT(watermerchant_nodes),
};

/* ------------------------------------------------------------------ Butch */

static int butch_reward_available(Game *g) {
  return player_flag(g, F_deathclaw_dead) && !player_flag(g, F_caravans_solved);
}

static const DialogOption butch_reward_options[] = {
  { .label = "Take the caps.", .next = NULL, .caps = 300,
    .set_flag = FLAG_SET(F_caravans_solved), .xp = 200 },
};

static const DialogOption butch_options[] = {
  { .label = "What happened to the caravans?", .next = "caravans" },
  { .label = "The deathclaw is dead.", .next = "reward",
    .avail = butch_reward_available },
  { .label = "I will look into it.", .next = "accept" },
  { .label = "Later.", .next = NULL },
};

static const DialogNode butch_nodes[] = {
  {
    .id = "start",
    .text = "Butch runs Far Go Traders from behind a desk piled with invoices. \"Two caravans "
            "in a month. Both headed north on the same road. Neither came back, and I am not "
            "sending a third until somebody explains that.\"",
    .options = butch_options, .noptions = COUNT(butch_options),
  },
  {
    .id = "caravans",
    .quest_on_enter = QUEST_SET(Q_caravans), .stage_on_enter = 1,
    .text = "\"I sent a scout as far as the caves east of here. He came back without his arm "
            "and with a story about a deathclaw. The cave is on the map if you want to be a "
            "hero. I pay for results.\"",
    .options = butch_options, .noptions = COUNT(butch_options),
  },
  {
    .id = "accept",
    .flag_on_enter = FLAG_SET(F_caravan_quest),
    .text = "\"Three hundred caps when the road is safe. Try not to become a caravan story "
            "yourself.\"",
    .end = 1,
  },
  {
    .id = "reward",
    .quest_on_enter = QUEST_SET(Q_caravans), .stage_on_enter = 2,
    .text = "Butch listens to the whole account without interrupting, which from him is "
            "practically a speech. \"Three hundred. And a discount on your next purchase, "
            "which I will probably forget.\"",
    .options = butch_reward_options, .noptions = COUNT(butch_reward_options),
  },
};

static const Npc butch = {
  .id = "butch", .name = "Butch", .nodes = butch_nodes, .nnodes = COUNT(butch_nodes),
};

/* ------------------------------------------------------------------ Decker */

static void buy_cathedral_info(Game *g) {
  g->p.caps -= 200;
  set_flag(g, F_cathedral_known, 1);
  advance_quest(g, Q_master, 2);
  gain_xp(g, 100);
  reveal_cathedral(g);
  g->discovered[find_location("boneyard")] = 1;
  ui_event("good", "Decker takes the caps and draws a route on the back of a menu. The "
                   "Cathedral is east of the Boneyard. He does not draw the part underground.");
}

static int decker_info_available(Game *g) {
  return !player_flag(g, F_cathedral_known) && g->p.caps >= 200;
}

static const DialogOption decker_options[] = {
  { .label = "What do you know about the Cathedral? (200 caps)", .next = "info",
    .avail = decker_info_available, .extra = buy_cathedral_info },
  { .label = "I am not for hire.", .next = "refuse" },
  { .label = "I will be leaving.", .next = NULL },
};

static const DialogOption decker_refuse_options[] = {
  { .label = "Draw instead.", .next = NULL, .extra = fight_decker },
  { .label = "Another time.", .next = NULL },
};

static const DialogNode decker_nodes[] = {
  {
    .id = "start",
    .text = "Decker sits alone at a card table with no cards on it. \"You are the one asking "
            "questions. I sell answers, and I sell other things. Which are you buying?\"",
    .options = decker_options, .noptions = COUNT(decker_options),
  },
  {
    .id = "info",
    .options = decker_options, .noptions = COUNT(decker_options),
    .text = "\"There is a cathedral east of the Boneyard. The people there wear robes and "
            "smile too much. Something underneath it is building an army, and the army is not "
            "made of people anymore. Two hundred caps and I will put it on your map.\"",
  },
  {
    .id = "refuse",
    .text = "\"A man with principles. Those are expensive in the Hub.\" His hand is already "
            "under the table.",
    .options = decker_refuse_options, .noptions = COUNT(decker_refuse_options),
  },
};

static const Npc decker = {
  .id = "decker", .name = "Decker", .nodes = decker_nodes, .nnodes = COUNT(decker_nodes),
};

/* ------------------------------------------------------------------ Loxley */

static const DialogOption loxley_options[] = {
  { .label = "I hear you can move things.", .next = "job" },
  { .label = "I have the necklace.", .next = "reward", .avail = necklace_ready,
    .take_item = ITEM_TAKE(I_NECKLACE), .set_flag = FLAG_SET(F_necklace_returned),
    .caps = 300, .xp = 200 },
  { .label = "Not interested.", .next = NULL },
};

static const DialogNode loxley_nodes[] = {
  {
    .id = "start",
    .text = "Loxley dresses like a clerk and moves like a man who has never been caught. "
            "\"Thieves' guild. We prefer 'freelance acquisitions'. What do you need?\"",
    .options = loxley_options, .noptions = COUNT(loxley_options),
  },
  {
    .id = "job",
    .flag_on_enter = FLAG_SET(F_loxley_met),
    .text = "\"A merchant on the north side has a silver necklace his wife wants back. Lift "
            "it, bring it here, and I will pay three hundred caps. No blood. Blood is bad for "
            "business.\"",
    .options = loxley_options, .noptions = COUNT(loxley_options),
  },
  {
    .id = "reward",
    .text = "\"Clean work. The merchant will blame his staff, his staff will blame the "
            "weather, and everybody stays employed.\"",
    .end = 1,
  },
};

static const Npc loxley = {
  .id = "loxley", .name = "Loxley", .nodes = loxley_nodes, .nnodes = COUNT(loxley_nodes),
};

/* ------------------------------------------------------------------ Jake */

static int jake_job_available(Game *g) {
  return !player_flag(g, F_jake_quest) && !player_flag(g, F_jake_rewarded)
         && !has_item(g, I_GUNPARTS) && !player_flag(g, F_jake_parts_taken);
}
static int jake_reward_available(Game *g) {
  return has_item(g, I_GUNPARTS) && !player_flag(g, F_jake_rewarded);
}

static const DialogOption jake_options[] = {
  { .label = "Need any work done?", .next = "job", .avail = jake_job_available },
  { .label = "I found your gun parts.", .next = "done", .avail = jake_reward_available,
    .take_item = ITEM_TAKE(I_GUNPARTS), .set_flag = FLAG_SET(F_jake_rewarded),
    .advance_quest = QUEST_SET(Q_jake), .stage = 3, .caps = 250, .xp = 200,
    .extra = jake_paid },
  { .label = "Show me your stock.", .next = NULL, .extra = shop_jake },
  { .label = "Goodbye.", .next = NULL },
};

static const DialogNode jake_nodes[] = {
  {
    .id = "start",
    .text = "Jake looks up from a rifle receiver with a jeweller's loupe screwed into one eye. "
            "\"Customers buy. Talkers waste my light. Which are you?\"",
    .options = jake_options, .noptions = COUNT(jake_options),
  },
  {
    .id = "job",
    .flag_on_enter = FLAG_SET(F_jake_quest),
    .quest_on_enter = QUEST_SET(Q_jake), .stage_on_enter = 1,
    .text = "\"A caravan came in light last month. The drivers said a deathclaw took the "
            "eastern cave, and a crate of pre-war gun parts went with it. Bring me the crate. "
            "Two hundred and fifty caps, and I will not ask how you got past the claws.\"",
    .options = jake_options, .noptions = COUNT(jake_options),
  },
  {
    .id = "done",
    .text = "Jake opens the crate, checks three serial numbers, and grunts. \"These are worth "
            "more than the caps. Do not tell anyone I said that.\"",
    .end = 1,
  },
};

static const Npc jake = {
  .id = "jake", .name = "Jake", .nodes = jake_nodes, .nnodes = COUNT(jake_nodes),
};

/* ------------------------------------------------------------------ areas */

static const Exit exits_gate[] = {
  { "Into the Hub", "north", "street" },
  { "East, to the caves", "east", "cave" },
};

static const Exit exits_street[] = {
  { "Water Merchants", "north", "water" },
  { "Far Go Traders", "east", "fargo" },
  { "Jake's Gun Shop", "west", "guns" },
  { "The Maltese Falcon", "south", "maltese" },
  { "Back to the gate", "south", "gate" },
};

static const Exit exits_water[] = { { "Back to the street", "south", "street" } };
static const char *const npcs_water[] = { "martha" };
static const Action actions_water[] = {
  { "Hire the Water Merchants (500 caps)", water_deal_available, hire_water },
};

static const Exit exits_fargo[] = { { "Back to the street", "west", "street" } };
static const char *const npcs_fargo[] = { "butch" };

static const Exit exits_guns[] = { { "Back to the street", "east", "street" } };
static const char *const npcs_guns[] = { "jake" };
static const Action actions_guns[] = { { "Browse the guns", NULL, shop_jake } };

static const Exit exits_maltese[] = { { "Back to the street", "north", "street" } };
static const char *const npcs_maltese[] = { "decker" };

static const Exit exits_loxley[] = { { "Back to the street", "up", "street" } };
static const char *const npcs_loxley[] = { "loxley" };
static const Action actions_loxley[] = {
  { "Lift the merchant's necklace", necklace_here, steal_necklace },
};

static const Exit exits_cave[] = { { "Back to the gate", "west", "gate" } };
static int parts_here(Game *g) {
  return player_flag(g, F_deathclaw_dead) && !player_flag(g, F_jake_parts_taken);
}
static void take_parts(Game *g) {
  if (!add_item(g, I_GUNPARTS, 1)) {
    ui_event("warn", "You have no room for the crate.");
    return;
  }
  set_flag(g, F_jake_parts_taken, 1);
  advance_quest(g, Q_jake, 2);
  gain_xp(g, 150);
  ui_event("loot", "Behind the bones is a caravan crate, still sealed. Gun parts, oiled and "
                   "wrapped against the dust.");
}
static const Action actions_cave[] = {
  { "Fight the deathclaw", deathclaw_here, fight_deathclaw },
  { "Search the caravan crates", parts_here, take_parts },
};

static const Area hub_areas[] = {
  {
    .id = "gate", .name = "Hub Gate",
    .desc = "The Hub is the biggest thing left standing: a wall of concrete and freight "
            "containers, a gate wide enough for brahmin, and guards who count everyone in.",
    .exits = exits_gate, .nexits = COUNT(exits_gate),
    .worldmap = 1,
  },
  {
    .id = "street", .name = "Hub Market",
    .desc = "Traders, beggars, and a man selling grilled meat of uncertain origin. The "
            "buildings here have actual upper floors, which in the wasteland is a boast.",
    .exits = exits_street, .nexits = COUNT(exits_street),
  },
  {
    .id = "water", .name = "Water Merchants",
    .desc = "A warehouse of pipes, tankers and pressure gauges. Water moves through this "
            "room in more quantity than you have seen in your life.",
    .exits = exits_water, .nexits = COUNT(exits_water),
    .npcs = npcs_water, .nnpcs = COUNT(npcs_water),
    .actions = actions_water, .nactions = COUNT(actions_water),
  },
  {
    .id = "fargo", .name = "Far Go Traders",
    .desc = "An office that smells of brahmin and ink. Maps on the wall, all of them with "
            "the northern route scratched out.",
    .exits = exits_fargo, .nexits = COUNT(exits_fargo),
    .npcs = npcs_fargo, .nnpcs = COUNT(npcs_fargo),
  },
  {
    .id = "guns", .name = "Jake's Gun Shop",
    .desc = "Racks of rifles, a workbench of parts, and a sign that says ALL SALES FINAL in "
            "three languages. Jake is missing two fingers.",
    .exits = exits_guns, .nexits = COUNT(exits_guns),
    .npcs = npcs_guns, .nnpcs = COUNT(npcs_guns),
    .actions = actions_guns, .nactions = COUNT(actions_guns),
  },
  {
    .id = "maltese", .name = "The Maltese Falcon",
    .desc = "A bar with no name on the door and a card game that stops when you walk in. "
            "Decker sits at the back table with his hands flat on the felt.",
    .exits = exits_maltese, .nexits = COUNT(exits_maltese),
    .npcs = npcs_maltese, .nnpcs = COUNT(npcs_maltese),
  },
  {
    .id = "loxley", .name = "Thieves' Guild",
    .desc = "A basement behind a laundry, lit by one bulb. Crates of other people's property "
            "are stacked with inventory labels.",
    .exits = exits_loxley, .nexits = COUNT(exits_loxley),
    .npcs = npcs_loxley, .nnpcs = COUNT(npcs_loxley),
    .actions = actions_loxley, .nactions = COUNT(actions_loxley),
  },
  {
    .id = "cave", .name = "Deathclaw Cave",
    .desc = "The cave mouth is hung with bones and the smell of old blood. Caravan crates are "
            "stacked at the back. Something in the dark is much larger than a man.",
    .exits = exits_cave, .nexits = COUNT(exits_cave),
    .actions = actions_cave, .nactions = COUNT(actions_cave),
  },
};

static const Npc *const hub_npcs[] = { &watermerchant, &butch, &decker, &loxley, &jake };

const Location loc_hub = {
  .id = "hub", .name = "The Hub", .travel_days = 3, .danger = 2,
  .entry = "gate",
  .intro = "The last real city in the wasteland, held together by trade and armed guards.",
  .areas = hub_areas, .nareas = COUNT(hub_areas),
  .npcs = hub_npcs, .nnpcs = COUNT(hub_npcs),
};
