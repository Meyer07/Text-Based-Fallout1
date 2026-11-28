#include "game.h"
#include "art.h"
#include "dice.h"
#include "ui.h"

#include <ctype.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <strings.h>

#define OPT_EXIT 1
#define OPT_NPC 2
#define OPT_ITEM 3
#define OPT_ACTION 4
#define OPT_WORLDMAP 5

typedef struct {
  int kind;
  int index;
  char label[192];
} Opt;

static void lower_copy(char *dst, const char *src, size_t size) {
  size_t i = 0;
  for (; src[i] && i + 1 < size; i++) dst[i] = (char)tolower((unsigned char)src[i]);
  dst[i] = '\0';
}

static int ci_contains(const char *haystack, const char *needle) {
  if (!*needle) return 1;
  size_t needle_len = strlen(needle);
  for (const char *p = haystack; *p; p++) {
    size_t i = 0;
    while (i < needle_len && p[i] &&
           tolower((unsigned char)p[i]) == tolower((unsigned char)needle[i]))
      i++;
    if (i == needle_len) return 1;
  }
  return 0;
}

static void status_bar(Game *g) {
  chem_update(g);
  Derived d;
  derived_stats(&g->p, &d);
  char water[40];
  if (g->water_days < 0) snprintf(water, sizeof water, "water: chip secured");
  else snprintf(water, sizeof water, "water: %d days", g->water_days);
  printf("  %sDay %d, %02d:00%s   HP %d/%d   AP %d   Caps %d   %s%s%s\n",
         ui_c(UI_DIM), g->day, g->hour, ui_r(),
         g->p.hp, d.max_hp, d.ap, g->p.caps,
         g->water_days >= 0 && g->water_days <= 20 ? ui_c(UI_RED) : ui_c(UI_GRAY),
         water, ui_r());
}

static const Npc *find_npc(const Location *loc, const char *id) {
  for (int i = 0; i < loc->nnpcs; i++)
    if (strcmp(loc->npcs[i]->id, id) == 0) return loc->npcs[i];
  return NULL;
}

static int npc_index(const Location *loc, const char *id) {
  for (int i = 0; i < loc->nnpcs; i++)
    if (strcmp(loc->npcs[i]->id, id) == 0) return i;
  return -1;
}

static int npc_present(Game *g, const Npc *npc) {
  return !npc->present || npc->present(g);
}

static int ground_items(Game *g, int *out, int max) {
  const Location *loc = LOCATIONS[g->loc];
  const Area *area = &loc->areas[g->area];
  int count = 0;
  unsigned int taken = g->taken[area_uid(g->loc, g->area)];

  for (int i = 0; i < area->nitems && count < max; i++) {
    if (taken & (1u << i)) continue;
    int id = item_by_id(area->items[i]);
    if (id >= 0) out[count++] = id;
  }
  for (int i = 0; i < g->ndropped && count < max; i++) {
    if (g->dropped[i].loc != g->loc || g->dropped[i].area != g->area) continue;
    out[count++] = g->dropped[i].item;
  }
  return count;
}

/* --------------------------------------------------------------------- commands */

static void cmd_sheet(Game *g) {
  chem_update(g);
  Derived d;
  derived_stats(&g->p, &d);
  ui_heading("CHARACTER SHEET");
  printf("  %s%s%s, %s   Level %d   XP %d/%d\n", ui_c(UI_BOLD), g->p.name, ui_r(),
         g->p.sex ? "female" : "male", g->p.level, g->p.xp, xp_for_level(g->p.level + 1));
  printf("  ST %d  PE %d  EN %d  CH %d  IN %d  AG %d  LK %d\n",
         g->p.s.strength, g->p.s.perception, g->p.s.endurance, g->p.s.charisma,
         g->p.s.intelligence, g->p.s.agility, g->p.s.luck);
  printf("  HP %d/%d   AC %d   AP %d   Carry %d/%d\n",
         g->p.hp, d.max_hp, d.ac, d.ap, carried_weight(&g->p), d.carry);
  printf("  Melee +%d   Sequence %d   Crit %d%%   Healing %d\n",
         d.melee_damage, d.sequence, d.crit_chance, d.healing_rate);
  if (d.rad_resist || d.poison_resist)
    printf("  Rad resist %d%%   Poison resist %d%%   Rads %d\n",
           d.rad_resist, d.poison_resist, g->p.rads);
  if (g->p.chem != CHEM_NONE) {
    long left = g->p.chem_until - ((long)g->day * 24 + g->hour);
    if (left < 0) left = 0;
    printf("  Chem: %s%s%s (%ldh remaining)\n", ui_c(UI_CYAN), chem_name(g->p.chem),
           ui_r(), left);
  }
  int addictions = chem_addicted_count(g);
  if (addictions > 0) {
    printf("  %sAddicted:%s", ui_c(UI_RED), ui_r());
    for (int i = 1; i < CHEM_COUNT; i++)
      if (g->p.addicted[i])
        printf(" %s%s", chem_name(i), g->p.withdraw_active[i] ? " (withdrawing)" : "");
    printf("\n");
  }
  printf("  Karma %s%d%s (%s)\n",
         g->karma >= 25 ? ui_c(UI_GREEN) : g->karma <= -25 ? ui_c(UI_RED) : ui_c(UI_GRAY),
         g->karma, ui_r(), karma_title(g->karma));
  printf("  %sReputation%s\n", ui_c(UI_BOLD), ui_r());
  for (int i = 0; i < REP_COUNT; i++) {
    int value = rep_value(g, i);
    printf("    %-28s %+4d  %s%s%s\n", FACTION_NAMES[i], value,
           value >= 10 ? ui_c(UI_GREEN) : value <= -10 ? ui_c(UI_RED) : ui_c(UI_GRAY),
           rep_label(value), ui_r());
  }
  if (g->p.crippled) {
    printf("  %sCrippled:%s", ui_c(UI_RED), ui_r());
    if (g->p.crippled & LIMB_LEFT_ARM) printf(" left arm");
    if (g->p.crippled & LIMB_RIGHT_ARM) printf(" right arm");
    if (g->p.crippled & LIMB_LEFT_LEG) printf(" left leg");
    if (g->p.crippled & LIMB_RIGHT_LEG) printf(" right leg");
    printf("\n");
  }
  printf("  Traits: ");
  if (g->p.ntraits == 0) printf("none");
  for (int i = 0; i < g->p.ntraits; i++)
    printf("%s%s", i ? ", " : "", TRAIT_TABLE[g->p.traits[i]].name);
  printf("\n  Perks: ");
  int any = 0;
  for (int i = 0; i < PERK_COUNT; i++) {
    if (!g->p.perks[i]) continue;
    printf("%s%s%s", any ? ", " : "", PERK_TABLE[i].name, g->p.perks[i] > 1 ? " x2" : "");
    any = 1;
  }
  if (!any) printf("none");
  printf("\n  Weapon: %s", g->p.weapon >= 0 ? ITEMS[g->p.weapon].name : "unarmed");
  if (g->p.weapon >= 0 && ITEMS[g->p.weapon].mag > 0)
    printf(" (%d/%d)", g->p.rounds[g->p.weapon], ITEMS[g->p.weapon].mag);
  printf("   Armor: %s\n", g->p.armor >= 0 ? ITEMS[g->p.armor].name : "none");

  ui_blank();
  printf("  %sSkills%s\n", ui_c(UI_BOLD), ui_r());
  for (int i = 0; i < SK_COUNT; i += 3) {
    for (int j = 0; j < 3 && i + j < SK_COUNT; j++) {
      int skill = i + j;
      printf("  %-16s %s%3d%%%s", SKILL_TABLE[skill].name, ui_c(UI_CYAN),
             skill_value(&g->p, skill), ui_r());
    }
    printf("\n");
  }
  if (g->p.skill_points > 0)
    ui_event("info", "You have %d unspent skill points. Use the 'skills' command.",
             g->p.skill_points);
}

static void cmd_inventory(Game *g) {
  ui_heading("INVENTORY");
  if (g->p.ninv == 0) {
    ui_text("Your pockets are empty.");
    return;
  }
  for (int i = 0; i < g->p.ninv; i++) {
    int item = g->p.inv[i].item;
    const char *mark = "";
    if (item == g->p.weapon) mark = " [equipped]";
    if (item == g->p.armor) mark = " [worn]";
    if (g->p.inv[i].qty > 1)
      printf("  %-24s x%-3d %s%s%s\n", ITEMS[item].name, g->p.inv[i].qty, ui_c(UI_DIM),
             mark, ui_r());
    else
      printf("  %-24s     %s%s%s\n", ITEMS[item].name, ui_c(UI_DIM), mark, ui_r());
  }
  Derived d;
  derived_stats(&g->p, &d);
  printf("  %sCarrying %d of %d kg.%s\n", ui_c(UI_GRAY), carried_weight(&g->p), d.carry,
         ui_r());
}

static void cmd_quests(Game *g) {
  ui_heading("JOURNAL");
  int any = 0;
  for (int q = 0; q < QUEST_COUNT; q++) {
    int stage = g->quests[q];
    if (stage <= 0) continue;
    any = 1;
    printf("  %s%s%s\n", ui_c(UI_BOLD), QUEST_TABLE[q].name, ui_r());
    ui_text(quest_stage_text(q, stage));
  }
  if (!any) ui_text("No open business. That is either good news or a lack of imagination.");
}

static void cmd_rep(Game *g) {
  ui_heading("REPUTATION");
  printf("  Karma %s%d%s - %s.\n",
         g->karma >= 25 ? ui_c(UI_GREEN) : g->karma <= -25 ? ui_c(UI_RED) : ui_c(UI_GRAY),
         g->karma, ui_r(), karma_title(g->karma));
  ui_blank();
  for (int i = 0; i < REP_COUNT; i++) {
    int value = rep_value(g, i);
    printf("  %s%-30s%s %+4d  %s%s%s\n", ui_c(UI_BOLD), FACTION_NAMES[i], ui_r(), value,
           value >= 10 ? ui_c(UI_GREEN) : value <= -10 ? ui_c(UI_RED) : ui_c(UI_GRAY),
           rep_label(value), ui_r());
  }
  ui_blank();
  ui_text("Factions that like you charge less and pay more. Idolized (75+) is the best "
          "standing; Vilified (-75 or worse) is the worst.");
}

static void cmd_skills(Game *g) {
  if (g->p.skill_points <= 0) {
    ui_event("info", "You have no skill points to spend.");
    return;
  }
  for (;;) {
    ui_heading("SKILL POINTS");
    printf("  %sUnspent: %d%s\n", ui_c(UI_YELLOW), g->p.skill_points, ui_r());
    for (int i = 0; i < SK_COUNT; i++)
      ui_menu_item(i + 1, "%-16s %3d%%", SKILL_TABLE[i].name, skill_value(&g->p, i));
    ui_menu_item(SK_COUNT + 1, "Done");

    int pick = ui_ask_number("Spend on which skill? ", SK_COUNT + 1);
    if (pick <= 0 || pick == SK_COUNT + 1) return;
    int skill = pick - 1;
    int current = g->p.skills[skill];
    int room = 200 - current;
    int max = g->p.skill_points < room ? g->p.skill_points : room;
    if (max <= 0) {
      ui_event("warn", "That skill is at its maximum.");
      continue;
    }
    char prompt[80];
    snprintf(prompt, sizeof prompt, "Points to add (1-%d, 0 cancel): ", max);
    int amount = ui_ask_number(prompt, max);
    if (amount <= 0) continue;
    g->p.skills[skill] += amount;
    g->p.skill_points -= amount;
    ui_event("good", "%s is now %d%%.", SKILL_TABLE[skill].name, g->p.skills[skill]);
  }
}

static void cmd_perks(Game *g) {
  if (g->pending_perks <= 0) {
    ui_event("info", "You have no perks to choose right now.");
    return;
  }
  int choices[PERK_COUNT];
  int count = 0;
  for (int i = 0; i < PERK_COUNT; i++)
    if (perk_available(&g->p, i)) choices[count++] = i;
  if (count == 0) {
    ui_event("warn", "No perks are available to you yet. Keep the choice for later.");
    return;
  }

  ui_heading("PERK");
  for (int i = 0; i < count; i++) {
    const PerkDef *def = &PERK_TABLE[choices[i]];
    ui_menu_item(i + 1, "%s%s", def->name, g->p.perks[choices[i]] ? " (higher rank)" : "");
    ui_say("    %s", def->desc);
  }
  int pick = ui_ask_number("Choose a perk (0 to decide later): ", count);
  if (pick <= 0) return;
  int perk = choices[pick - 1];
  g->p.perks[perk]++;
  g->pending_perks--;
  ui_event("good", "You gain the %s perk.", PERK_TABLE[perk].name);

  if (perk == P_TAG) {
    ui_blank();
    for (int i = 0; i < SK_COUNT; i++)
      ui_menu_item(i + 1, "%s (%d%%)", SKILL_TABLE[i].name, g->p.skills[i]);
    int skill = ui_ask_number("Tag which skill? ", SK_COUNT);
    if (skill > 0) {
      g->p.skills[skill - 1] += 20;
      if (g->p.skills[skill - 1] > 200) g->p.skills[skill - 1] = 200;
      ui_event("good", "%s rises to %d%%.", SKILL_TABLE[skill - 1].name,
               g->p.skills[skill - 1]);
    }
  }
}

static void cmd_use(Game *g, const char *target) {
  for (int i = 0; i < g->p.ninv; i++) {
    int item = g->p.inv[i].item;
    if (!ci_contains(ITEMS[item].name, target)) continue;
    if (ITEMS[item].heal <= 0 && ITEMS[item].rads <= 0 && ITEMS[item].chem == CHEM_NONE) {
      ui_event("info", "There is nothing to use the %s for here.", ITEMS[item].name);
      return;
    }
    remove_item(g, item, 1);
    if (ITEMS[item].chem != CHEM_NONE) {
      chem_use(g, ITEMS[item].chem, ITEMS[item].addiction);
      return;
    }
    if (ITEMS[item].heal > 0) {
      heal_player(g, ITEMS[item].heal);
      ui_event("good", "You use the %s.", ITEMS[item].name);
    }
    if (ITEMS[item].rads > 0) {
      g->p.rads -= ITEMS[item].rads;
      if (g->p.rads < 0) g->p.rads = 0;
      ui_event("good", "The %s flushes radiation from your body.", ITEMS[item].name);
    }
    sync_player(g);
    return;
  }
  ui_event("warn", "You do not have that.");
}

static void cmd_equip(Game *g, const char *target) {
  for (int i = 0; i < g->p.ninv; i++) {
    int item = g->p.inv[i].item;
    if (!ci_contains(ITEMS[item].name, target)) continue;
    if (ITEMS[item].type == IT_WEAPON) {
      g->p.weapon = item;
      if (ITEMS[item].mag > 0 && g->p.rounds[item] == 0) {
        int loaded = reload_weapon(g);
        if (loaded > 0)
          ui_event("info", "You load %d rounds into the %s.", loaded, ITEMS[item].name);
      }
      ui_event("good", "You ready the %s.", ITEMS[item].name);
      return;
    }
    if (ITEMS[item].type == IT_ARMOR) {
      g->p.armor = item;
      sync_player(g);
      ui_event("good", "You put on the %s.", ITEMS[item].name);
      return;
    }
    ui_event("info", "You cannot equip that.");
    return;
  }
  ui_event("warn", "You are not carrying that.");
}

static void cmd_drop(Game *g, const char *target) {
  for (int i = 0; i < g->p.ninv; i++) {
    int item = g->p.inv[i].item;
    if (!ci_contains(ITEMS[item].name, target)) continue;
    if (item == g->p.weapon || item == g->p.armor) {
      ui_event("warn", "Unequip it first.");
      return;
    }
    if (ITEMS[item].type == IT_QUEST) {
      ui_event("warn", "That is too important to leave on the ground.");
      return;
    }
    if (g->ndropped >= MAX_DROPPED) {
      ui_event("warn", "There is too much junk on the ground already.");
      return;
    }
    remove_item(g, item, 1);
    g->dropped[g->ndropped].loc = g->loc;
    g->dropped[g->ndropped].area = g->area;
    g->dropped[g->ndropped].item = item;
    g->ndropped++;
    ui_event("info", "You drop the %s.", ITEMS[item].name);
    return;
  }
  ui_event("warn", "You are not carrying that.");
}

static void cmd_rest(Game *g) {
  Derived d;
  derived_stats(&g->p, &d);
  g->hour += 8;
  int crossed = 0;
  while (g->hour >= 24) { g->hour -= 24; crossed++; }
  if (crossed > 0) {
    advance_days(g, crossed);
    if (g->game_over == OVER_WATER) return;
  }
  heal_player(g, d.healing_rate * 2 + 4);
  chem_update(g);
  ui_event("info", "You rest for eight hours and tend your wounds.");
  sync_player(g);
}

static void cmd_help(void) {
  ui_heading("COMMANDS");
  ui_text("You can type a number from the menu, or a command:");
  ui_text("look, sheet, inv, quests, rep, skills, perks, doctor, map, go north, talk seth, "
          "take spear, use stimpak, equip rifle, reload, drop junk, rest, save [1-3], "
          "quicksave, load [1-3], quit.");
  ui_text("Each vault dweller keeps one save slot, chosen when they are created. Bare "
          "'save' and 'quicksave' write that slot and overwrite it; bare 'load' reads it. "
          "'save 2' or 'load 2' reaches another slot by hand.");
  ui_text("Combat accepts numbers only. Aimed shots trade accuracy for criticals; armour "
          "subtracts damage threshold before resistance.");
}

static void cmd_doctor(Game *g) {
  if (!g->p.crippled) {
    ui_event("info", "Nothing is broken. Save your bandages.");
    return;
  }
  if (!skill_check(&g->p, SK_DOCTOR, -10)) {
    ui_event("bad", "You make it worse. The pain goes white for a second.");
    hurt_player(g, 3);
    return;
  }
  int limb = 0;
  if (g->p.crippled & LIMB_LEFT_ARM) limb = LIMB_LEFT_ARM;
  else if (g->p.crippled & LIMB_RIGHT_ARM) limb = LIMB_RIGHT_ARM;
  else if (g->p.crippled & LIMB_LEFT_LEG) limb = LIMB_LEFT_LEG;
  else if (g->p.crippled & LIMB_RIGHT_LEG) limb = LIMB_RIGHT_LEG;
  g->p.crippled &= ~limb;
  g->hour++;
  if (g->hour >= 24) { g->hour -= 24; advance_days(g, 1); }
  ui_event("good", "You set and splint your %s. It will hold.", cripple_name(limb));
}

/* An explicit slot wins; otherwise save over the slot this run came from. */
static int slot_arg(const Game *g, const char *rest) {
  if (rest && *rest) {
    int n = atoi(rest);
    if (n >= 1 && n <= 3) return n;
  }
  if (g->last_slot >= 1 && g->last_slot <= 3) return g->last_slot;
  return 1;
}

static void cmd_save(Game *g, const char *rest) {
  int slot = slot_arg(g, rest);

  /* An explicit slot may hold somebody else's dweller; ask before replacing
     them. A bare save always lands in this dweller's own slot. */
  char who[40];
  if (rest && *rest && slot_dweller(slot, who, sizeof who) &&
      strcmp(who, g->p.name) != 0) {
    ui_blank();
    printf("  %sSlot %d belongs to %s.%s\n", ui_c(UI_YELLOW), slot, who, ui_r());
    ui_menu_item(1, "Overwrite %s", who);
    ui_menu_item(2, "Keep their save");
    if (ui_ask_number("> ", 2) != 1) {
      ui_event("info", "Saved nothing. Slot %d still belongs to %s.", slot, who);
      return;
    }
  }

  if (save_game(g, slot)) {
    g->last_slot = slot;
    ui_event("good", "Game saved to slot %d.", slot);
  } else {
    ui_event("bad", "Could not write the save file.");
  }
}

static void cmd_load(Game *g, const char *rest) {
  int slot = slot_arg(g, rest);
  if (!save_exists(slot)) {
    ui_event("warn", "Slot %d is empty.", slot);
    return;
  }
  if (load_game(g, slot)) {
    ui_event("good", "Loaded slot %d.", slot);
    g->mode = MODE_AREA;
  } else {
    ui_event("bad", "That save could not be read.");
  }
}

/* --------------------------------------------------------------------- area turn */

static void take_ground(Game *g, int item_index, int *ground, int count) {
  (void)count;
  for (int i = 0; i < g->ndropped; i++) {
    if (g->dropped[i].loc != g->loc || g->dropped[i].area != g->area) continue;
    if (g->dropped[i].item != item_index) continue;
    if (!add_item(g, item_index, 1)) {
      ui_event("warn", "You have no room for that.");
      return;
    }
    for (int j = i; j < g->ndropped - 1; j++) g->dropped[j] = g->dropped[j + 1];
    g->ndropped--;
    ui_event("loot", "You pick up the %s.", ITEMS[item_index].name);
    return;
  }

  const Area *area = &LOCATIONS[g->loc]->areas[g->area];
  int uid = area_uid(g->loc, g->area);
  for (int i = 0; i < area->nitems; i++) {
    if (item_by_id(area->items[i]) != item_index) continue;
    if (g->taken[uid] & (1u << i)) continue;
    if (!add_item(g, item_index, 1)) {
      ui_event("warn", "You have no room for that.");
      return;
    }
    g->taken[uid] |= (1u << i);
    ui_event("loot", "You pick up the %s.", ITEMS[item_index].name);
    return;
  }
  (void)ground;
}

void area_turn(Game *g) {
  const Location *loc = LOCATIONS[g->loc];
  const Area *area = &loc->areas[g->area];

  ui_heading("%s - %s", loc->name, area->name);
  status_bar(g);

  int uid = area_uid(g->loc, g->area);
  if (!g->seen[uid]) {
    g->seen[uid] = 1;
    art_area(loc->id, area->id);
  }

  ui_blank();
  ui_text(area->dyn_desc ? area->dyn_desc(g) : area->desc);

  int ground[16];
  int ground_count = ground_items(g, ground, 16);

  ui_blank();
  for (int i = 0; i < area->nnpcs; i++) {
    const Npc *npc = find_npc(loc, area->npcs[i]);
    if (npc && npc_present(g, npc)) printf("  %s%s is here.%s\n", ui_c(UI_CYAN), npc->name, ui_r());
  }
  for (int i = 0; i < ground_count; i++)
    printf("  %sYou see %s here.%s\n", ui_c(UI_YELLOW), ITEMS[ground[i]].name, ui_r());

  Opt opts[32];
  int nopt = 0;

  for (int i = 0; i < area->nexits && nopt < 30; i++) {
    opts[nopt].kind = OPT_EXIT;
    opts[nopt].index = i;
    snprintf(opts[nopt].label, sizeof opts[nopt].label, "%s%s%s%s",
             area->exits[i].label,
             area->exits[i].dir ? " (" : "",
             area->exits[i].dir ? area->exits[i].dir : "",
             area->exits[i].dir ? ")" : "");
    nopt++;
  }
  for (int i = 0; i < area->nnpcs && nopt < 30; i++) {
    int index = npc_index(loc, area->npcs[i]);
    if (index < 0) continue;
    const Npc *npc = loc->npcs[index];
    if (!npc_present(g, npc)) continue;
    opts[nopt].kind = OPT_NPC;
    opts[nopt].index = index;
    snprintf(opts[nopt].label, sizeof opts[nopt].label, "Talk to %s", npc->name);
    nopt++;
  }
  for (int i = 0; i < ground_count && nopt < 30; i++) {
    opts[nopt].kind = OPT_ITEM;
    opts[nopt].index = i;
    snprintf(opts[nopt].label, sizeof opts[nopt].label, "Take the %s", ITEMS[ground[i]].name);
    nopt++;
  }
  for (int i = 0; i < area->nactions && nopt < 30; i++) {
    const Action *action = &area->actions[i];
    if (action->avail && !action->avail(g)) continue;
    opts[nopt].kind = OPT_ACTION;
    opts[nopt].index = i;
    snprintf(opts[nopt].label, sizeof opts[nopt].label, "%s", action->label);
    nopt++;
  }
  if (area->worldmap && nopt < 30) {
    opts[nopt].kind = OPT_WORLDMAP;
    opts[nopt].index = 0;
    snprintf(opts[nopt].label, sizeof opts[nopt].label, "Leave for the wasteland");
    nopt++;
  }

  ui_blank();
  if (nopt == 0) {
    ui_text("There is nothing to do here.");
  } else {
    for (int i = 0; i < nopt; i++) ui_menu_item(i + 1, "%s", opts[i].label);
  }

  char *input = ui_ask("> ");
  if (!input) {
    g->last_ending = 5;
    g->finished = 1;
    return;
  }
  if (*input == '\0') { free(input); return; }

  int number = atoi(input);
  if (number >= 1 && number <= nopt) {
    Opt *opt = &opts[number - 1];
    switch (opt->kind) {
      case OPT_EXIT: {
        int target = find_area(loc, area->exits[opt->index].to_area);
        if (target >= 0) enter_area(g, g->loc, target);
        break;
      }
      case OPT_NPC: {
        const Npc *npc = loc->npcs[opt->index];
        dialogue_run(g, npc);
        break;
      }
      case OPT_ITEM: {
        int item = ground[opt->index];
        take_ground(g, item, ground, ground_count);
        break;
      }
      case OPT_ACTION: {
        Action *action = (Action *)&area->actions[opt->index];
        if (action->run) action->run(g);
        break;
      }
      case OPT_WORLDMAP:
        g->mode = MODE_WORLDMAP;
        break;
      default: break;
    }
    free(input);
    return;
  }

  char verb[32] = {0};
  char rest[256] = {0};
  sscanf(input, "%31s %255[^\n]", verb, rest);
  char lower[32];
  lower_copy(lower, verb, sizeof lower);
  char target[256];
  lower_copy(target, rest, sizeof target);

  if (strcmp(lower, "help") == 0 || strcmp(lower, "?") == 0) cmd_help();
  else if (strcmp(lower, "sheet") == 0 || strcmp(lower, "stats") == 0) cmd_sheet(g);
  else if (strcmp(lower, "inv") == 0 || strcmp(lower, "i") == 0) cmd_inventory(g);
  else if (strcmp(lower, "quests") == 0 || strcmp(lower, "j") == 0) cmd_quests(g);
  else if (strcmp(lower, "rep") == 0 || strcmp(lower, "reputation") == 0) cmd_rep(g);
  else if (strcmp(lower, "skills") == 0) cmd_skills(g);
  else if (strcmp(lower, "perks") == 0) cmd_perks(g);
  else if (strcmp(lower, "doctor") == 0) cmd_doctor(g);
  else if (strcmp(lower, "map") == 0 || strcmp(lower, "travel") == 0) {
    if (area->worldmap) g->mode = MODE_WORLDMAP;
    else ui_event("info", "You need to reach the edge of this place before you can leave.");
  } else if (strcmp(lower, "use") == 0) cmd_use(g, target);
  else if (strcmp(lower, "equip") == 0 || strcmp(lower, "wield") == 0) cmd_equip(g, target);
  else if (strcmp(lower, "reload") == 0) {
    int loaded = reload_weapon(g);
    if (loaded > 0) ui_event("info", "You load %d rounds.", loaded);
    else ui_event("info", "Nothing to reload.");
  } else if (strcmp(lower, "drop") == 0) cmd_drop(g, target);
  else if (strcmp(lower, "rest") == 0 || strcmp(lower, "sleep") == 0) cmd_rest(g);
  else if (strcmp(lower, "wait") == 0) {
    g->hour++;
    if (g->hour >= 24) { g->hour -= 24; advance_days(g, 1); }
    ui_event("info", "An hour passes.");
  } else if (strcmp(lower, "save") == 0 || strcmp(lower, "quicksave") == 0 ||
             strcmp(lower, "qsave") == 0) cmd_save(g, rest);
  else if (strcmp(lower, "load") == 0) cmd_load(g, rest);
  else if (strcmp(lower, "quit") == 0 || strcmp(lower, "exit") == 0) {
    g->last_ending = 5;
    g->finished = 1;
  } else if (strcmp(lower, "look") == 0 || strcmp(lower, "l") == 0) {
    ui_text(area->dyn_desc ? area->dyn_desc(g) : area->desc);
  } else if (strcmp(lower, "go") == 0 || strcmp(lower, "walk") == 0) {
    int found = -1;
    for (int i = 0; i < area->nexits; i++) {
      if (area->exits[i].dir && ci_contains(area->exits[i].dir, target)) found = i;
      if (ci_contains(area->exits[i].label, target)) found = i;
    }
    if (found < 0 && area->nexits == 1) found = 0;
    if (found >= 0) {
      int destination = find_area(loc, area->exits[found].to_area);
      if (destination >= 0) enter_area(g, g->loc, destination);
    } else {
      ui_event("warn", "You cannot go that way.");
    }
  } else if (strcmp(lower, "talk") == 0 || strcmp(lower, "speak") == 0) {
    const Npc *found = NULL;
    for (int i = 0; i < area->nnpcs; i++) {
      const Npc *npc = find_npc(loc, area->npcs[i]);
      if (!npc || !npc_present(g, npc)) continue;
      if (ci_contains(npc->name, target) || ci_contains(npc->id, target)) found = npc;
    }
    if (found) dialogue_run(g, found);
    else ui_event("warn", "There is nobody here by that name.");
  } else if (strcmp(lower, "take") == 0 || strcmp(lower, "get") == 0) {
    for (int i = 0; i < ground_count; i++) {
      if (ci_contains(ITEMS[ground[i]].name, target)) {
        take_ground(g, ground[i], ground, ground_count);
        break;
      }
    }
  } else if (strcmp(lower, "n") == 0 || strcmp(lower, "s") == 0 ||
             strcmp(lower, "e") == 0 || strcmp(lower, "w") == 0 ||
             strcmp(lower, "north") == 0 || strcmp(lower, "south") == 0 ||
             strcmp(lower, "east") == 0 || strcmp(lower, "west") == 0) {
    int found = -1;
    for (int i = 0; i < area->nexits; i++) {
      if (area->exits[i].dir && ci_contains(area->exits[i].dir, lower)) found = i;
      if (area->exits[i].dir && ci_contains(lower, area->exits[i].dir)) found = i;
    }
    if (found < 0 && area->nexits == 1) found = 0;
    if (found >= 0) {
      int destination = find_area(loc, area->exits[found].to_area);
      if (destination >= 0) enter_area(g, g->loc, destination);
    } else {
      ui_event("warn", "You cannot go that way.");
    }
  } else {
    ui_event("info", "Unknown command. Type 'help' for the list.");
  }

  free(input);
}

/* --------------------------------------------------------------------- world map */

static const char *danger_label(int danger) {
  if (danger <= 1) return "quiet";
  if (danger == 2) return "unsettled";
  if (danger == 3) return "dangerous";
  return "lethal";
}

void enter_area(Game *g, int loc, int area) {
  g->loc = loc;
  g->area = area;
  g->mode = MODE_AREA;
}

void travel_to(Game *g, int loc_index) {
  if (loc_index < 0 || loc_index >= NLOCATIONS_TOTAL) return;
  const Location *loc = LOCATIONS[loc_index];

  int days = loc->travel_days;
  if (player_has_perk(&g->p, P_PATHFINDER)) days = (days * 3 + 3) / 4;
  if (days < 1) days = 1;

  ui_blank();
  ui_say("You strike out for %s. The road takes %d day%s.", loc->name, days,
         days == 1 ? "" : "s");
  advance_days(g, days);
  if (g->game_over == OVER_WATER) return;

  heal_player(g, days * 2);
  g->discovered[loc_index] = 1;
  g->loc = loc_index;
  int entry = find_area(loc, loc->entry);
  g->area = entry < 0 ? 0 : entry;
  g->mode = MODE_AREA;

  if (loc->intro) ui_text(loc->intro);

  int encounter = 20 + loc->danger * 8 - skill_value(&g->p, SK_OUTDOORSMAN) / 4;
  if (days > 1) encounter += 5;
  if (dice_chance(encounter <= 0 ? 0 : encounter)) {
    content_random_encounter(g, loc->danger);
    if (g->in_combat) return;
  }
  enter_area(g, loc_index, g->area);
}

void world_map_turn(Game *g) {
  ui_heading("THE WASTELAND");
  status_bar(g);
  ui_text("Dust, cracked asphalt, and the bones of a country that used to be somewhere. "
          "Pick a direction.");

  int choices[16];
  int count = 0;
  for (int i = 0; i < NLOCATIONS_TOTAL && count < 16; i++) {
    if (!g->discovered[i]) continue;
    choices[count] = i;
    const Location *loc = LOCATIONS[i];
    ui_menu_item(count + 1, "%-22s %d day%s   %s%s%s", loc->name, loc->travel_days,
                 loc->travel_days == 1 ? "" : "s", ui_c(UI_GRAY),
                 danger_label(loc->danger), ui_r());
    count++;
  }
  ui_menu_item(count + 1, "Stay here");

  int pick = ui_ask_number("Travel to: ", count + 1);
  if (pick <= 0 || pick == count + 1) {
    g->mode = MODE_AREA;
    return;
  }
  travel_to(g, choices[pick - 1]);
}

void start_endgame(Game *g) {
  g->last_ending = 4;
  g->finished = 1;
}

void game_run(Game *g) {
  for (;;) {
    while (!g->finished && g->game_over == OVER_NONE) {
      if (g->in_combat) {
        combat_run(g);
        continue;
      }
      if (g->mode == MODE_WORLDMAP) world_map_turn(g);
      else area_turn(g);
    }
    if (g->finished) break;
    endings_run(g);
    if (g->finished) break;
    if (g->game_over != OVER_NONE) {
      /* Nothing to fall back to; the run is over. */
      g->finished = 1;
      break;
    }
  }
}

void join_companion(Game *g, int index, int hp) {
  if (index < 0 || index >= MAX_COMPANIONS) return;
  g->companions[index].joined = 1;
  g->companions[index].dead = 0;
  g->companions[index].hp = hp;
  g->companions[index].max_hp = hp;
}
