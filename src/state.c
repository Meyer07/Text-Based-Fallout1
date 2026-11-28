#include "game.h"
#include "dice.h"
#include "ui.h"

#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/stat.h>

const Location *game_location(const Game *g) { return LOCATIONS[g->loc]; }

const Area *game_area(const Game *g) { return &LOCATIONS[g->loc]->areas[g->area]; }

int find_location(const char *id) {
  for (int i = 0; i < NLOCATIONS_TOTAL; i++)
    if (strcmp(LOCATIONS[i]->id, id) == 0) return i;
  return -1;
}

int find_area(const Location *loc, const char *id) {
  for (int i = 0; i < loc->nareas; i++)
    if (strcmp(loc->areas[i].id, id) == 0) return i;
  return -1;
}

int area_uid(int loc, int area) { return loc * 8 + area; }

static int find_item_slot(const Player *p, int item) {
  for (int i = 0; i < p->ninv; i++)
    if (p->inv[i].item == item) return i;
  return -1;
}

int count_item(const Game *g, int item) {
  int count = 0;
  for (int i = 0; i < g->p.ninv; i++)
    if (g->p.inv[i].item == item) count += g->p.inv[i].qty;
  return count;
}

int has_item(const Game *g, int item) { return count_item(g, item) > 0; }

int inv_has_room(const Game *g) { return g->p.ninv < MAX_INV; }

int add_item(Game *g, int item, int qty) {
  if (item < 0 || item >= ITEM_COUNT || qty <= 0) return 0;
  if (item_is_stackable(item)) {
    int slot = find_item_slot(&g->p, item);
    if (slot >= 0) {
      g->p.inv[slot].qty += qty;
      return 1;
    }
  }
  if (g->p.ninv >= MAX_INV) return 0;
  g->p.inv[g->p.ninv].item = item;
  g->p.inv[g->p.ninv].qty = qty;
  g->p.ninv++;
  return 1;
}

int remove_item(Game *g, int item, int qty) {
  if (qty <= 0) return 1;
  int remaining = qty;
  for (int i = 0; i < g->p.ninv && remaining > 0; i++) {
    if (g->p.inv[i].item != item) continue;
    int take = g->p.inv[i].qty < remaining ? g->p.inv[i].qty : remaining;
    g->p.inv[i].qty -= take;
    remaining -= take;
    if (g->p.inv[i].qty == 0) {
      for (int j = i; j < g->p.ninv - 1; j++) g->p.inv[j] = g->p.inv[j + 1];
      g->p.ninv--;
      i--;
    }
  }
  return remaining == 0;
}

int player_flag(const Game *g, int flag) {
  if (flag < 0 || flag >= FLAG_COUNT) return 0;
  return g->flags[flag] != 0;
}

void set_flag(Game *g, int flag, int value) {
  if (flag < 0 || flag >= FLAG_COUNT) return;
  g->flags[flag] = value ? 1 : 0;
}

int quest_stage(const Game *g, int quest) {
  if (quest < 0 || quest >= QUEST_COUNT) return 0;
  return g->quests[quest];
}

void set_quest(Game *g, int quest, int stage) {
  if (quest < 0 || quest >= QUEST_COUNT) return;
  if (stage < 0) stage = 0;
  if (stage > 5) stage = 5;
  g->quests[quest] = stage;
}

void advance_quest(Game *g, int quest, int stage) {
  if (quest < 0 || quest >= QUEST_COUNT) return;
  if (stage > g->quests[quest]) g->quests[quest] = stage;
}

void sync_player(Game *g) {
  Derived d;
  derived_stats(&g->p, &d);
  if (g->p.hp > d.max_hp) g->p.hp = d.max_hp;
  if (g->p.hp < 0) g->p.hp = 0;
  if (g->p.weapon >= ITEM_COUNT) g->p.weapon = I_NONE;
  if (g->p.armor >= ITEM_COUNT) g->p.armor = I_NONE;
}

void gain_xp(Game *g, int amount) {
  if (amount <= 0) return;
  int bonus = 100 + perk_rank(&g->p, P_SWIFT_LEARNER) * 5;
  int gained = amount * bonus / 100;
  g->p.xp += gained;
  ui_event("good", "You gain %d experience points.", gained);

  while (g->p.level < 21 && g->p.xp >= xp_for_level(g->p.level + 1)) {
    g->p.level++;
    int gain = hp_gain_per_level(effective_endurance(&g->p));
    g->p.hp_bonus += gain;
    g->p.hp += gain;
    Derived d;
    derived_stats(&g->p, &d);
    g->p.skill_points += d.skill_points;
    ui_event("good", "Level up! You are now level %d. +%d HP, +%d skill points.",
             g->p.level, gain, d.skill_points);
    if (g->p.level % 3 == 0) {
      g->pending_perks++;
      ui_event("info", "You may choose a perk (use the 'perks' command).");
    }
  }
  sync_player(g);
}

void heal_player(Game *g, int amount) {
  Derived d;
  derived_stats(&g->p, &d);
  g->p.hp += amount;
  if (g->p.hp > d.max_hp) g->p.hp = d.max_hp;
}

void hurt_player(Game *g, int amount) {
  g->p.hp -= amount;
  if (g->p.hp < 0) g->p.hp = 0;
}

int reload_weapon(Game *g) {
  int weapon = g->p.weapon;
  if (weapon < 0) return 0;
  const ItemDef *def = &ITEMS[weapon];
  if (def->mag <= 0) return 0;
  int missing = def->mag - g->p.rounds[weapon];
  if (missing <= 0) return 0;
  int available = count_item(g, def->ammo);
  int take = missing < available ? missing : available;
  if (take <= 0) return 0;
  remove_item(g, def->ammo, take);
  g->p.rounds[weapon] += take;
  return take;
}

/* Traders restock when the calendar crosses a week boundary. */
static void restock_if_week_turned(Game *g, int day_before) {
  if (day_before / SHOP_RESTOCK_DAYS == g->day / SHOP_RESTOCK_DAYS) return;
  shops_restock();
  ui_event("info", "A new week on the road: the traders have restocked their shelves.");
}

void rest_hours(Game *g, int hours) {
  Derived d;
  derived_stats(&g->p, &d);
  int day_before = g->day;
  g->hour += hours;
  while (g->hour >= 24) {
    g->hour -= 24;
    g->day++;
  }
  restock_if_week_turned(g, day_before);
  heal_player(g, d.healing_rate * hours / 8 + 1);
  ui_event("info", "You rest. Eight hours pass, and your wounds knit a little.");
}

void advance_days(Game *g, int days) {
  if (days <= 0) return;
  int day_before = g->day;
  g->day += days;
  restock_if_week_turned(g, day_before);
  if (g->water_days > 0) {
    g->water_days -= days;
    if (g->water_days <= 0) {
      g->water_days = 0;
      g->game_over = OVER_WATER;
    }
  }
}

/* ------------------------------------------------------------------ save/load */

const char *save_path(int slot) {
  static char buffer[64];
  if (slot < 1) slot = 1;
  if (slot > MAX_SLOTS) slot = MAX_SLOTS;
  snprintf(buffer, sizeof buffer, "saves/slot%d.sav", slot);
  return buffer;
}

int save_exists(int slot) {
  FILE *f = fopen(save_path(slot), "r");
  if (!f) return 0;
  fclose(f);
  return 1;
}

static void write_ints(FILE *f, const char *key, const int *values, int count) {
  fprintf(f, "%s=", key);
  for (int i = 0; i < count; i++) fprintf(f, "%s%d", i ? " " : "", values[i]);
  fprintf(f, "\n");
}

int save_game(const Game *g, int slot) {
  mkdir("saves", 0755);
  FILE *f = fopen(save_path(slot), "w");
  if (!f) return 0;

  fprintf(f, "TXT_FALLOUT 1\n");
  fprintf(f, "name=%s\n", g->p.name);
  fprintf(f, "sex=%d\n", g->p.sex);
  int special[7] = {
    g->p.s.strength, g->p.s.perception, g->p.s.endurance, g->p.s.charisma,
    g->p.s.intelligence, g->p.s.agility, g->p.s.luck,
  };
  write_ints(f, "special", special, 7);
  write_ints(f, "traits", g->p.traits, g->p.ntraits);
  write_ints(f, "tags", g->p.tags, MAX_TAGS);
  write_ints(f, "skills", g->p.skills, SK_COUNT);
  write_ints(f, "perks", g->p.perks, PERK_COUNT);
  fprintf(f, "level=%d\n", g->p.level);
  fprintf(f, "xp=%d\n", g->p.xp);
  fprintf(f, "hp=%d\n", g->p.hp);
  fprintf(f, "hpbonus=%d\n", g->p.hp_bonus);
  fprintf(f, "skillpoints=%d\n", g->p.skill_points);
  fprintf(f, "rads=%d\n", g->p.rads);
  fprintf(f, "chem=%d\n", g->p.chem);
  fprintf(f, "chemuntil=%ld\n", g->p.chem_until);
  write_ints(f, "chemstat", g->p.chem_stat, 7);
  fprintf(f, "chemap=%d\n", g->p.chem_ap);
  fprintf(f, "chemdamage=%d\n", g->p.chem_damage);
  fprintf(f, "chemdr=%d\n", g->p.chem_dr);
  fprintf(f, "chemrad=%d\n", g->p.chem_rad_resist);
  write_ints(f, "addicted", g->p.addicted, CHEM_COUNT);
  write_ints(f, "withdrawactive", g->p.withdraw_active, CHEM_COUNT);
  write_ints(f, "withdrawstat", g->p.withdraw_stat, 7);
  fprintf(f, "caps=%d\n", g->p.caps);
  fprintf(f, "kills=%d\n", g->p.kills);
  fprintf(f, "crippled=%d\n", g->p.crippled);
  fprintf(f, "weapon=%s\n", g->p.weapon >= 0 ? ITEMS[g->p.weapon].id : "none");
  fprintf(f, "armor=%s\n", g->p.armor >= 0 ? ITEMS[g->p.armor].id : "none");
  write_ints(f, "rounds", g->p.rounds, ITEM_COUNT);

  fprintf(f, "inv=");
  for (int i = 0; i < g->p.ninv; i++) {
    if (i) fprintf(f, ",");
    fprintf(f, "%s:%d", ITEMS[g->p.inv[i].item].id, g->p.inv[i].qty);
  }
  fprintf(f, "\n");

  fprintf(f, "loc=%s\n", LOCATIONS[g->loc]->id);
  fprintf(f, "area=%s\n", LOCATIONS[g->loc]->areas[g->area].id);
  fprintf(f, "time=%d %d\n", g->day, g->hour);
  fprintf(f, "water=%d\n", g->water_days);
  fprintf(f, "difficulty=%d\n", g->difficulty);
  fprintf(f, "glowtrips=%d\n", g->glow_trips);

  fprintf(f, "discovered=");
  for (int i = 0; i < NLOCATIONS_TOTAL; i++) {
    if (i) fprintf(f, ",");
    if (g->discovered[i]) fprintf(f, "%s", LOCATIONS[i]->id);
  }
  fprintf(f, "\n");

  fprintf(f, "flags=");
  for (int i = 0; i < FLAG_COUNT; i++) fprintf(f, "%s%d", i ? " " : "", g->flags[i]);
  fprintf(f, "\n");

  write_ints(f, "quests", g->quests, QUEST_COUNT);
  write_ints(f, "rep", g->rep, REP_COUNT);
  fprintf(f, "karma=%d\n", g->karma);
  write_ints(f, "pending", &g->pending_perks, 1);

  fprintf(f, "taken=");
  for (int i = 0; i < MAX_AREAS; i++) fprintf(f, "%s%u", i ? " " : "", g->taken[i]);
  fprintf(f, "\n");

  fprintf(f, "seen=");
  for (int i = 0; i < MAX_AREAS; i++) fprintf(f, "%s%u", i ? " " : "", g->seen[i]);
  fprintf(f, "\n");

  fprintf(f, "dropped=");
  for (int i = 0; i < g->ndropped; i++) {
    if (i) fprintf(f, ",");
    fprintf(f, "%s:%s:%s", LOCATIONS[g->dropped[i].loc]->id,
            LOCATIONS[g->dropped[i].loc]->areas[g->dropped[i].area].id,
            ITEMS[g->dropped[i].item].id);
  }
  fprintf(f, "\n");

  for (int i = 0; i < MAX_COMPANIONS; i++)
    fprintf(f, "comp%d=%d %d %d %d\n", i, g->companions[i].joined,
            g->companions[i].dead, g->companions[i].hp, g->companions[i].max_hp);

  fclose(f);
  return 1;
}

static int parse_ints(const char *text, int *out, int max) {
  int count = 0;
  char buffer[4096];
  snprintf(buffer, sizeof buffer, "%s", text);
  char *saveptr = NULL;
  for (char *token = strtok_r(buffer, " ", &saveptr); token;
       token = strtok_r(NULL, " ", &saveptr)) {
    if (count >= max) break;
    out[count++] = atoi(token);
  }
  return count;
}

static int parse_unsigned(const char *text, unsigned int *out, int max) {
  int count = 0;
  char buffer[8192];
  snprintf(buffer, sizeof buffer, "%s", text);
  char *saveptr = NULL;
  for (char *token = strtok_r(buffer, " ", &saveptr); token;
       token = strtok_r(NULL, " ", &saveptr)) {
    if (count >= max) break;
    out[count++] = (unsigned int)strtoul(token, NULL, 10);
  }
  return count;
}

int load_game(Game *g, int slot) {
  FILE *f = fopen(save_path(slot), "r");
  if (!f) return 0;

  memset(g, 0, sizeof *g);
  g->p.weapon = I_NONE;
  g->p.armor = I_NONE;
  g->water_days = 150;
  g->difficulty = DIFF_NORMAL;   /* saves written before difficulty existed */
  g->loc = 0;
  g->area = 0;

  char *line = NULL;
  size_t cap = 0;
  ssize_t len;
  int version_ok = 0;

  while ((len = getline(&line, &cap, f)) >= 0) {
    (void)len;
    while (len > 0 && (line[len - 1] == '\n' || line[len - 1] == '\r')) line[--len] = '\0';
    char *eq = strchr(line, '=');
    if (!eq) {
      if (strncmp(line, "TXT_FALLOUT", 11) == 0) version_ok = 1;
      continue;
    }
    *eq = '\0';
    char *key = line;
    char *value = eq + 1;

    if (strcmp(key, "name") == 0) snprintf(g->p.name, sizeof g->p.name, "%s", value);
    else if (strcmp(key, "sex") == 0) g->p.sex = atoi(value);
    else if (strcmp(key, "special") == 0) {
      int v[7] = {0};
      parse_ints(value, v, 7);
      g->p.s.strength = v[0]; g->p.s.perception = v[1]; g->p.s.endurance = v[2];
      g->p.s.charisma = v[3]; g->p.s.intelligence = v[4]; g->p.s.agility = v[5];
      g->p.s.luck = v[6];
    } else if (strcmp(key, "traits") == 0) {
      g->p.ntraits = parse_ints(value, g->p.traits, MAX_TRAITS);
    } else if (strcmp(key, "tags") == 0) {
      parse_ints(value, g->p.tags, MAX_TAGS);
    } else if (strcmp(key, "skills") == 0) {
      parse_ints(value, g->p.skills, SK_COUNT);
    } else if (strcmp(key, "perks") == 0) {
      parse_ints(value, g->p.perks, PERK_COUNT);
    } else if (strcmp(key, "level") == 0) g->p.level = atoi(value);
    else if (strcmp(key, "xp") == 0) g->p.xp = atoi(value);
    else if (strcmp(key, "hp") == 0) g->p.hp = atoi(value);
    else if (strcmp(key, "hpbonus") == 0) g->p.hp_bonus = atoi(value);
    else if (strcmp(key, "skillpoints") == 0) g->p.skill_points = atoi(value);
    else if (strcmp(key, "rads") == 0) g->p.rads = atoi(value);
    else if (strcmp(key, "chem") == 0) {
      int chem = atoi(value);
      g->p.chem = (chem > CHEM_NONE && chem < CHEM_COUNT) ? chem : CHEM_NONE;
    } else if (strcmp(key, "chemuntil") == 0) g->p.chem_until = atol(value);
    else if (strcmp(key, "chemstat") == 0) parse_ints(value, g->p.chem_stat, 7);
    else if (strcmp(key, "chemap") == 0) g->p.chem_ap = atoi(value);
    else if (strcmp(key, "chemdamage") == 0) g->p.chem_damage = atoi(value);
    else if (strcmp(key, "chemdr") == 0) g->p.chem_dr = atoi(value);
    else if (strcmp(key, "chemrad") == 0) g->p.chem_rad_resist = atoi(value);
    else if (strcmp(key, "addicted") == 0)
      parse_ints(value, g->p.addicted, CHEM_COUNT);
    else if (strcmp(key, "withdrawactive") == 0)
      parse_ints(value, g->p.withdraw_active, CHEM_COUNT);
    else if (strcmp(key, "withdrawstat") == 0)
      parse_ints(value, g->p.withdraw_stat, 7);
    else if (strcmp(key, "caps") == 0) g->p.caps = atoi(value);
    else if (strcmp(key, "kills") == 0) g->p.kills = atoi(value);
    else if (strcmp(key, "crippled") == 0) g->p.crippled = atoi(value);
    else if (strcmp(key, "weapon") == 0) g->p.weapon = item_by_id(value);
    else if (strcmp(key, "armor") == 0) g->p.armor = item_by_id(value);
    else if (strcmp(key, "rounds") == 0) parse_ints(value, g->p.rounds, ITEM_COUNT);
    else if (strcmp(key, "inv") == 0) {
      char buffer[4096];
      snprintf(buffer, sizeof buffer, "%s", value);
      char *saveptr = NULL;
      for (char *token = strtok_r(buffer, ",", &saveptr); token;
           token = strtok_r(NULL, ",", &saveptr)) {
        char *colon = strchr(token, ':');
        if (!colon) continue;
        *colon = '\0';
        int item = item_by_id(token);
        int qty = atoi(colon + 1);
        if (item >= 0 && qty > 0 && g->p.ninv < MAX_INV) {
          g->p.inv[g->p.ninv].item = item;
          g->p.inv[g->p.ninv].qty = qty;
          g->p.ninv++;
        }
      }
    } else if (strcmp(key, "loc") == 0) {
      int index = find_location(value);
      if (index >= 0) g->loc = index;
    } else if (strcmp(key, "area") == 0) {
      int index = find_area(LOCATIONS[g->loc], value);
      if (index >= 0) g->area = index;
    } else if (strcmp(key, "time") == 0) {
      int t[2] = {1, 8};
      parse_ints(value, t, 2);
      g->day = t[0];
      g->hour = t[1];
    } else if (strcmp(key, "water") == 0) g->water_days = atoi(value);
    else if (strcmp(key, "difficulty") == 0) {
      int diff = atoi(value);
      g->difficulty = (diff >= 0 && diff < DIFF_COUNT) ? diff : DIFF_NORMAL;
    }
    else if (strcmp(key, "glowtrips") == 0) {
      int trips = atoi(value);
      g->glow_trips = trips > 0 ? trips : 0;   /* old saves have no count */
    }
    else if (strcmp(key, "discovered") == 0) {
      char buffer[1024];
      snprintf(buffer, sizeof buffer, "%s", value);
      char *saveptr = NULL;
      for (char *token = strtok_r(buffer, ",", &saveptr); token;
           token = strtok_r(NULL, ",", &saveptr)) {
        int index = find_location(token);
        if (index >= 0) g->discovered[index] = 1;
      }
    } else if (strcmp(key, "flags") == 0) {
      int v[FLAG_COUNT];
      int n = parse_ints(value, v, FLAG_COUNT);
      for (int i = 0; i < n; i++) g->flags[i] = v[i] ? 1 : 0;
    } else if (strcmp(key, "quests") == 0) {
      parse_ints(value, g->quests, QUEST_COUNT);
    } else if (strcmp(key, "rep") == 0) {
      parse_ints(value, g->rep, REP_COUNT);
    } else if (strcmp(key, "karma") == 0) {
      g->karma = atoi(value);
    } else if (strcmp(key, "pending") == 0) g->pending_perks = atoi(value);
    else if (strcmp(key, "taken") == 0) {
      parse_unsigned(value, g->taken, MAX_AREAS);
    } else if (strcmp(key, "seen") == 0) {
      parse_unsigned(value, g->seen, MAX_AREAS);
    } else if (strcmp(key, "dropped") == 0) {
      char buffer[4096];
      snprintf(buffer, sizeof buffer, "%s", value);
      char *saveptr = NULL;
      for (char *token = strtok_r(buffer, ",", &saveptr); token;
           token = strtok_r(NULL, ",", &saveptr)) {
        char *first = strchr(token, ':');
        if (!first) continue;
        *first = '\0';
        char *second = strchr(first + 1, ':');
        if (!second) continue;
        *second = '\0';
        int loc = find_location(token);
        int item = item_by_id(second + 1);
        if (loc < 0 || item < 0) continue;
        int area = find_area(LOCATIONS[loc], first + 1);
        if (area < 0) continue;
        if (g->ndropped < MAX_DROPPED) {
          g->dropped[g->ndropped].loc = loc;
          g->dropped[g->ndropped].area = area;
          g->dropped[g->ndropped].item = item;
          g->ndropped++;
        }
      }
    } else if (strncmp(key, "comp", 4) == 0) {
      int index = atoi(key + 4);
      if (index >= 0 && index < MAX_COMPANIONS) {
        int v[4] = {0};
        parse_ints(value, v, 4);
        g->companions[index].joined = v[0];
        g->companions[index].dead = v[1];
        g->companions[index].hp = v[2];
        g->companions[index].max_hp = v[3];
      }
    }
  }
  free(line);
  fclose(f);

  if (!version_ok) return 0;
  if (g->p.name[0] == '\0') return 0;
  g->last_slot = slot;
  sync_player(g);
  return 1;
}

int restart_from_save(Game *g) {
  int slot = g->last_slot;
  if (slot < 1 || slot > 3) return 0;
  if (!save_exists(slot)) return 0;

  Game loaded;
  if (!load_game(&loaded, slot)) return 0;

  *g = loaded;
  g->game_over = OVER_NONE;
  g->finished = 0;
  g->in_combat = 0;
  g->mode = MODE_AREA;
  return 1;
}

/* The name of the vault dweller living in a slot, or 0 if the slot is empty or
   unreadable. This is what pairs a dweller with their slot. */
int slot_dweller(int slot, char *out, size_t size) {
  if (!out || size == 0) return 0;
  if (!save_exists(slot)) return 0;
  Game peek;
  if (!load_game(&peek, slot)) return 0;
  snprintf(out, size, "%s", peek.p.name);
  return 1;
}

int save_summary(int slot, char *out, size_t size) {
  if (!out || size == 0) return 0;
  Game peek;
  if (!load_game(&peek, slot)) return 0;
  snprintf(out, size, "%s, level %d - %s, %s, day %d %02d:00", peek.p.name, peek.p.level,
           game_location(&peek)->name, game_area(&peek)->name, peek.day, peek.hour);
  return 1;
}

/* ------------------------------------------------------------------ new game */

void game_new(Game *g, const char *name, int sex, Special s,
              const int *traits, int ntraits, const int *tags) {
  memset(g, 0, sizeof *g);
  snprintf(g->p.name, sizeof g->p.name, "%s", name && *name ? name : "Dweller");
  g->p.sex = sex;
  g->p.s = s;
  g->p.ntraits = ntraits;
  for (int i = 0; i < ntraits; i++) g->p.traits[i] = traits[i];
  for (int i = 0; i < MAX_TAGS; i++) g->p.tags[i] = tags[i];

  int is_tagged[SK_COUNT] = {0};
  for (int i = 0; i < MAX_TAGS; i++)
    if (tags[i] >= 0 && tags[i] < SK_COUNT) is_tagged[tags[i]] = 1;

  for (int skill = 0; skill < SK_COUNT; skill++) {
    int value = base_skill(skill, &g->p.s) + trait_skill_bonus(g->p.traits, g->p.ntraits, skill);
    if (is_tagged[skill]) value *= 2;
    if (value < 0) value = 0;
    if (value > 200) value = 200;
    g->p.skills[skill] = value;
  }

  g->p.level = 1;
  g->p.caps = 0;
  g->p.weapon = I_NONE;
  g->p.armor = I_NONE;
  Derived d;
  derived_stats(&g->p, &d);
  g->p.hp = d.max_hp;

  g->day = 1;
  g->hour = 8;
  g->water_days = 150;
  g->difficulty = DIFF_NORMAL;
  g->glow_trips = 0;
  g->loc = find_location("vault13");
  if (g->loc < 0) g->loc = 0;
  g->area = 0;
  g->mode = MODE_AREA;
  g->discovered[g->loc] = 1;
  int shady = find_location("shadySands");
  if (shady >= 0) g->discovered[shady] = 1;

  add_item(g, I_VAULTSUIT, 1);
  g->p.armor = I_VAULTSUIT;
  add_item(g, I_KNIFE, 1);
  g->p.weapon = I_KNIFE;
  g->p.rounds[I_KNIFE] = 0;
  for (int i = 0; i < MAX_COMPANIONS; i++) g->companions[i].max_hp = 0;
  sync_player(g);
}

void log_line(Game *g, const char *text) {
  (void)g;
  ui_text(text);
}
