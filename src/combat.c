#include "game.h"
#include "dice.h"
#include "ui.h"

#include <stdio.h>
#include <stdlib.h>
#include <string.h>

typedef struct {
  const char *name;
  int penalty;
  int crit;
} AimSpot;

static const AimSpot AIM_SPOTS[] = {
  { "torso", 0, 0 },
  { "head", -40, 20 },
  { "eyes", -60, 40 },
  { "groin", -30, 15 },
  { "arms", -20, 10 },
  { "legs", -20, 10 },
};

#define AIM_COUNT ((int)(sizeof AIM_SPOTS / sizeof AIM_SPOTS[0]))

/* The player is the underdog in the raw numbers (starting small-guns skill is a
   third of a raider's accuracy, and most encounters are two or three
   hostiles), so combat is tilted in their favour by the edge their difficulty
   picked at character creation: their attacks are EDGE points more accurate and
   do +EDGE% damage after armour, incoming attacks are EDGE points less
   accurate and do -EDGE% damage. See DIFFICULTY_TABLE in rules.c. */

static int outgoing_damage(const Game *g, int damage) {
  return damage * (100 + difficulty_edge(g->difficulty)) / 100;
}

static int incoming_damage(const Game *g, int damage) {
  int out = damage * (100 - difficulty_edge(g->difficulty)) / 100;
  return out < 1 ? 1 : out;
}

static const ItemDef *current_weapon(const Game *g) {
  if (g->p.weapon < 0) return NULL;
  return &ITEMS[g->p.weapon];
}

static int current_skill(const Game *g) {
  const ItemDef *w = current_weapon(g);
  return w ? w->skill : SK_UNARMED;
}

static int player_ac(const Game *g) {
  Derived d;
  derived_stats(&g->p, &d);
  return d.ac;
}

static int attack_ap(Game *g, int aimed) {
  const ItemDef *w = current_weapon(g);
  int ap = w ? (aimed ? (w->aimed_ap ? w->aimed_ap : w->ap + 1) : w->ap) : 3;
  if (w && w->mag > 0) {
    if (has_trait(&g->p, TR_FAST_SHOT)) ap--;
    if (player_has_perk(&g->p, P_BONUS_ROF)) ap--;
  }
  return ap < 2 ? 2 : ap;
}

static int burst_ap(Game *g) {
  (void)g;
  return 6;
}

static int alive_count(const Game *g) {
  int count = 0;
  for (int i = 0; i < g->combat.n; i++)
    if (g->combat.enemies[i].alive) count++;
  return count;
}

static Enemy *alive_enemy(Game *g, int nth) {
  int seen = 0;
  for (int i = 0; i < g->combat.n; i++) {
    if (!g->combat.enemies[i].alive) continue;
    if (seen++ == nth) return &g->combat.enemies[i];
  }
  return NULL;
}

static int choose_target(Game *g, int *out_index) {
  int alive = alive_count(g);
  if (alive <= 0) return 0;
  if (alive == 1) {
    for (int i = 0; i < g->combat.n; i++)
      if (g->combat.enemies[i].alive) {
        *out_index = i;
        return 1;
      }
  }
  ui_blank();
  for (int n = 0; n < alive; n++) {
    Enemy *e = alive_enemy(g, n);
    ui_menu_item(n + 1, "%s (%d/%d HP)", e->def->name, e->hp, e->max_hp);
  }
  int pick = ui_ask_number("Target (0 to cancel): ", alive);
  if (pick <= 0) return 0;
  for (int n = 0; n < alive; n++) {
    if (n == pick - 1) {
      Enemy *e = alive_enemy(g, n);
      *out_index = (int)(e - g->combat.enemies);
      return 1;
    }
  }
  return 0;
}

static int hit_chance(Game *g, const Enemy *e, int aimed, int distance) {
  const ItemDef *w = current_weapon(g);
  int chance = skill_value(&g->p, current_skill(g));
  int range = w ? w->range : 1;

  if (aimed) chance += AIM_SPOTS[aimed].penalty;
  if (distance > range) {
    int penalty = (distance - range) * 5;
    if (player_has_perk(&g->p, P_SHARPSHOOTER)) penalty /= 2;
    chance -= penalty;
  }
  chance -= e->def->ac;

  if (g->p.crippled & (LIMB_LEFT_ARM | LIMB_RIGHT_ARM)) chance -= 15;
  chance += difficulty_edge(g->difficulty);
  if (w && w->min_strength > effective_strength(&g->p)) chance -= 20;
  if (has_trait(&g->p, TR_ONE_HANDER)) {
    if (w && w->one_handed) chance += 10;
    else if (w && w->two_handed) chance -= 10;
  }
  if ((g->hour < 6 || g->hour >= 20) && !player_has_perk(&g->p, P_NIGHT_VISION))
    chance -= 10;

  return dice_clampi(chance, 5, 95);
}

static int armor_damage(int damage, int dt, int dr, int pierce) {
  dt -= pierce;
  if (dt < 0) dt = 0;
  if (dr < 0) dr = 0;
  if (dr > 95) dr = 95;
  int out = damage - dt;
  if (out <= 0) return 0;
  out = out * (100 - dr) / 100;
  return out < 0 ? 0 : out;
}

static int roll_attack_damage(Game *g, int *is_melee) {
  const ItemDef *w = current_weapon(g);
  Derived d;
  derived_stats(&g->p, &d);

  int damage;
  if (w) damage = dice_range(w->dmg_min, w->dmg_max);
  else damage = dice_range(1, 3);
  *is_melee = (!w || w->mag == 0);
  if (*is_melee) damage += d.melee_damage;
  damage += g->p.chem_damage;
  if (has_trait(&g->p, TR_BLOODY_MESS)) damage = damage * 105 / 100;
  return damage;
}

static void enemy_dies(Game *g, Enemy *e) {
  e->alive = 0;
  e->hp = 0;
  g->p.kills++;
  const char *name = e->def->name;
  const char *flavour = has_trait(&g->p, TR_BLOODY_MESS)
    ? "%s comes apart in a way you will remember."
    : "%s falls.";
  ui_event("good", flavour, name);
}

static void player_attack(Game *g, int aimed, int spot) {
  int cost = attack_ap(g, aimed);
  if (g->combat.ap < cost) {
    ui_event("warn", "Not enough Action Points.");
    return;
  }
  const ItemDef *w = current_weapon(g);
  if (w && w->mag > 0) {
    if (g->p.rounds[g->p.weapon] <= 0) {
      ui_event("warn", "The %s is empty. Reload first.", w->name);
      return;
    }
  }

  int index = 0;
  if (!choose_target(g, &index)) return;
  Enemy *e = &g->combat.enemies[index];

  int chance = hit_chance(g, e, aimed, g->combat.distance);
  g->combat.ap -= cost;
  if (w && w->mag > 0) g->p.rounds[g->p.weapon]--;

  const char *weapon_name = w ? w->name : "fists";
  if (aimed) {
    ui_say("You aim at the %s's %s with your %s (%d%% to hit).",
           e->def->name, AIM_SPOTS[spot].name, weapon_name, chance);
  } else {
    ui_say("You attack the %s with your %s (%d%% to hit).", e->def->name, weapon_name, chance);
  }

  if (dice_roll(100) > chance) {
    ui_event("warn", "You miss.");
    return;
  }

  Derived d;
  derived_stats(&g->p, &d);
  int crit = d.crit_chance + (aimed ? AIM_SPOTS[spot].crit : 0);
  int bypass = 0;
  int instant = 0;
  int stun = 0;
  int multiplier = 100;

  if (dice_roll(100) <= crit) {
    int effect = dice_roll(100)
      + (aimed ? AIM_SPOTS[spot].crit / 2 : 0)
      + perk_rank(&g->p, P_BETTER_CRIT) * 20;
    if (effect >= 100) instant = 1;
    else if (effect >= 80) { bypass = 1; multiplier = 200; }
    else if (effect >= 60) { bypass = 1; stun = 1; multiplier = 150; }
    else if (effect >= 40) multiplier = 200;
    else if (effect >= 20) multiplier = 150;
    else multiplier = 125;
    ui_event("good", "Critical hit!");
  }

  int is_melee = 0;
  int damage = roll_attack_damage(g, &is_melee);
  damage = damage * multiplier / 100;

  if (instant) {
    ui_event("good", "The hit finds something vital. %s dies instantly.", e->def->name);
    enemy_dies(g, e);
    return;
  }

  int final = bypass ? damage
                     : armor_damage(damage, e->def->dt, e->def->dr, w ? w->pierce : 0);
  if (final < 1) final = 1;
  final = outgoing_damage(g, final);
  e->hp -= final;
  ui_event("combat", "You hit the %s for %d damage.", e->def->name, final);

  if (stun) {
    e->stun = 1;
    ui_event("info", "The %s is staggered.", e->def->name);
  }
  if (aimed && spot != 0 && e->hp > 0 && dice_chance(45)) {
    e->crippled = 1;
    ui_event("info", "The %s is wounded in the %s.", e->def->name, AIM_SPOTS[spot].name);
  }
  if (e->hp <= 0) enemy_dies(g, e);
}

static void player_burst(Game *g) {
  const ItemDef *w = current_weapon(g);
  if (!w || w->burst <= 0) {
    ui_event("warn", "This weapon cannot fire a burst.");
    return;
  }
  int cost = burst_ap(g);
  if (g->combat.ap < cost) {
    ui_event("warn", "Not enough Action Points.");
    return;
  }
  if (g->p.rounds[g->p.weapon] < w->burst) {
    ui_event("warn", "Not enough rounds loaded for a burst.");
    return;
  }
  int index = 0;
  if (!choose_target(g, &index)) return;

  g->combat.ap -= cost;
  g->p.rounds[g->p.weapon] -= w->burst;
  ui_event("combat", "You spray the %s with the %s.", g->combat.enemies[index].def->name, w->name);

  for (int shot = 0; shot < w->burst; shot++) {
    Enemy *e = &g->combat.enemies[index];
    if (!e->alive) break;
    int chance = dice_clampi(skill_value(&g->p, w->skill) - e->def->ac - 10
                               + difficulty_edge(g->difficulty), 5, 90);
    if (dice_roll(100) > chance) continue;
    int damage = dice_range(w->dmg_min, w->dmg_max);
    int final = armor_damage(damage, e->def->dt, e->def->dr, w->pierce);
    if (final < 1) final = 1;
    final = outgoing_damage(g, final);
    e->hp -= final;
    ui_say("A round hits the %s for %d damage.", e->def->name, final);
    if (e->hp <= 0) enemy_dies(g, e);
  }
}

static void player_move(Game *g, int closer) {
  int max_hexes = g->combat.ap;
  if (g->p.crippled & (LIMB_LEFT_LEG | LIMB_RIGHT_LEG)) max_hexes /= 2;
  if (max_hexes < 1) {
    ui_event("warn", "You cannot move.");
    return;
  }
  if (closer && g->combat.distance <= 1) {
    ui_event("info", "You are already at arm's reach.");
    return;
  }
  if (!closer && g->combat.distance >= 30) {
    ui_event("info", "You cannot back away any further.");
    return;
  }

  char prompt[64];
  snprintf(prompt, sizeof prompt, "Move how many hexes? (1-%d, 0 cancel): ", max_hexes);
  int hexes = ui_ask_number(prompt, max_hexes);
  if (hexes <= 0) return;

  int step = g->combat.ap / max_hexes;
  if (step < 1) step = 1;
  g->combat.ap -= hexes * step;
  if (g->combat.ap < 0) g->combat.ap = 0;
  if (closer) g->combat.distance -= hexes;
  else g->combat.distance += hexes;
  if (g->combat.distance < 1) g->combat.distance = 1;
  ui_event("info", "Distance is now %d hexes.", g->combat.distance);
}

static void combat_use_item(Game *g) {
  int choices[16];
  int count = 0;
  for (int i = 0; i < g->p.ninv && count < 16; i++) {
    int item = g->p.inv[i].item;
    if (ITEMS[item].heal > 0 || ITEMS[item].rads > 0 || ITEMS[item].chem != CHEM_NONE)
      choices[count++] = item;
  }
  if (count == 0) {
    ui_event("warn", "You have nothing usable.");
    return;
  }
  ui_blank();
  for (int i = 0; i < count; i++)
    ui_menu_item(i + 1, "%s x%d", ITEMS[choices[i]].name, count_item(g, choices[i]));
  int pick = ui_ask_number("Use which? (0 cancel): ", count);
  if (pick <= 0) return;

  int item = choices[pick - 1];
  int cost = player_has_perk(&g->p, P_QUICK_POCKETS) ? 0 : 2;
  if (g->combat.ap < cost) {
    ui_event("warn", "Not enough Action Points.");
    return;
  }
  g->combat.ap -= cost;
  remove_item(g, item, 1);
  if (ITEMS[item].heal > 0) {
    heal_player(g, ITEMS[item].heal);
    ui_event("good", "You use the %s and recover health.", ITEMS[item].name);
  }
  if (ITEMS[item].rads > 0) {
    g->p.rads -= ITEMS[item].rads;
    if (g->p.rads < 0) g->p.rads = 0;
    ui_event("good", "The %s flushes radiation from your body.", ITEMS[item].name);
  }
  if (ITEMS[item].chem != CHEM_NONE)
    chem_use(g, ITEMS[item].chem, ITEMS[item].addiction);
  sync_player(g);
}

static void player_reload(Game *g) {
  const ItemDef *w = current_weapon(g);
  if (!w || w->mag <= 0) {
    ui_event("info", "Your weapon does not use ammunition.");
    return;
  }
  if (g->combat.ap < 2) {
    ui_event("warn", "Not enough Action Points.");
    return;
  }
  int loaded = reload_weapon(g);
  if (loaded <= 0) {
    ui_event("warn", "You have no %s.", ITEMS[w->ammo].name);
    return;
  }
  g->combat.ap -= 2;
  ui_event("info", "You load %d rounds. %d/%d.", loaded, g->p.rounds[g->p.weapon], w->mag);
}

static void companion_phase(Game *g) {
  static const struct {
    const char *name;
    int weapon;
    int skill;
    int dmg_min;
    int dmg_max;
  } COMPANIONS[MAX_COMPANIONS] = {
    { "Ian", I_PISTOL10, 55, 5, 12 },
    { "Dogmeat", I_NONE, 60, 8, 14 },
  };

  for (int i = 0; i < MAX_COMPANIONS; i++) {
    if (!g->companions[i].joined || g->companions[i].dead) continue;
    if (alive_count(g) == 0) return;
    Enemy *e = alive_enemy(g, dice_pick(alive_count(g)));
    if (!e) continue;
    int chance = dice_clampi(COMPANIONS[i].skill - e->def->ac + 15, 15, 90);
    if (dice_roll(100) > chance) {
      ui_say("%s misses the %s.", COMPANIONS[i].name, e->def->name);
      continue;
    }
    int damage = dice_range(COMPANIONS[i].dmg_min, COMPANIONS[i].dmg_max);
    int final = armor_damage(damage, e->def->dt, e->def->dr, 0);
    if (final < 1) final = 1;
    e->hp -= final;
    ui_say("%s hits the %s for %d damage.", COMPANIONS[i].name, e->def->name, final);
    if (e->hp <= 0) enemy_dies(g, e);
  }
}

static int enemy_hit_chance(const Game *g, const Enemy *e) {
  return dice_clampi(e->def->skill + 20 - player_ac(g) - difficulty_edge(g->difficulty), 10, 90);
}

static void enemy_phase(Game *g) {
  for (int i = 0; i < g->combat.n; i++) {
    Enemy *e = &g->combat.enemies[i];
    if (!e->alive) continue;
    if (e->stun) {
      e->stun = 0;
      ui_say("The %s is still recovering.", e->def->name);
      continue;
    }

    const ItemDef *weapon = e->def->weapon >= 0 ? &ITEMS[e->def->weapon] : NULL;
    int range = weapon ? weapon->range : 1;

    if (g->combat.distance > range) {
      int move = 4;
      if (e->crippled) move = 2;
      g->combat.distance -= move;
      if (g->combat.distance < 1) g->combat.distance = 1;
      ui_say("The %s closes to %d hexes.", e->def->name, g->combat.distance);
      if (g->combat.distance > range) continue;
    }

    int chance = enemy_hit_chance(g, e);
    if (dice_roll(100) > chance) {
      ui_say("The %s misses you.", e->def->name);
      continue;
    }

    int damage = dice_range(e->def->dmg_min, e->def->dmg_max);
    int dt = 0, dr = 0;
    if (g->p.armor >= 0) { dt = ITEMS[g->p.armor].dt; dr = ITEMS[g->p.armor].dr; }
    dr += perk_rank(&g->p, P_TOUGHNESS) * 10;
    dr += g->p.chem_dr;
    int final = armor_damage(damage, dt, dr, 0);
    if (final < 1) final = 1;
    final = incoming_damage(g, final);
    hurt_player(g, final);
    ui_event("combat", "The %s hits you for %d damage.", e->def->name, final);

    if (e->def->poison > 0) {
      g->p.hp -= e->def->poison;
      ui_say("Poison burns through you for %d more damage.", e->def->poison);
    }
    if (g->p.hp <= 0) {
      g->p.hp = 0;
      g->combat.killer = e->def->name;
      g->combat.killer_damage = final + (e->def->poison > 0 ? e->def->poison : 0);
      g->in_combat = 0;
      g->game_over = OVER_DEATH;
      ui_event("bad", "You collapse. The wasteland keeps going without you.");
      return;
    }
  }
}

static void combat_victory(Game *g) {
  int xp_total = 0;
  int caps_total = 0;
  for (int i = 0; i < g->combat.n; i++) {
    const EnemyDef *def = g->combat.enemies[i].def;
    xp_total += def->xp;
    if (def->caps_max > 0) caps_total += dice_range(def->caps_min, def->caps_max);
    if (def->loot_item >= 0 && dice_chance(def->loot_chance)) {
      if (add_item(g, def->loot_item, 1))
        ui_event("loot", "You take %s from the body.", ITEMS[def->loot_item].name);
    }
  }
  if (player_has_perk(&g->p, P_FORTUNE)) caps_total *= 2;
  if (caps_total > 0) {
    g->p.caps += caps_total;
    ui_event("loot", "You collect %d caps.", caps_total);
  }
  g->in_combat = 0;
  if (xp_total > 0) gain_xp(g, xp_total);
  if (g->combat.on_win) g->combat.on_win(g);
}

static void combat_status(Game *g) {
  chem_update(g);
  Derived d;
  derived_stats(&g->p, &d);
  ui_blank();
  printf("  %sRound %d%s   Distance %d hex%s   %sAP %d/%d%s   HP %d/%d\n",
         ui_c(UI_BOLD), g->combat.round, ui_r(), g->combat.distance,
         g->combat.distance == 1 ? "" : "es",
         ui_c(UI_CYAN), g->combat.ap, d.ap, ui_r(), g->p.hp, d.max_hp);
  int alive = 0;
  for (int i = 0; i < g->combat.n; i++) {
    const Enemy *e = &g->combat.enemies[i];
    if (!e->alive) continue;
    alive++;
    if (player_has_perk(&g->p, P_AWARENESS)) {
      printf("  %s%d)%s %s  %d/%d HP  AC %d  DR %d%%\n", ui_c(UI_BOLD), alive, ui_r(),
             e->def->name, e->hp, e->max_hp, e->def->ac, e->def->dr);
    } else {
      printf("  %s%d)%s %s  %d/%d HP\n", ui_c(UI_BOLD), alive, ui_r(),
             e->def->name, e->hp, e->max_hp);
    }
  }
}

static void player_phase(Game *g) {
  companion_phase(g);
  if (alive_count(g) == 0) return;

  for (;;) {
    if (g->p.hp <= 0 || alive_count(g) == 0) return;
    if (g->combat.ap <= 0) return;

    combat_status(g);

    typedef struct { const char *label; int code; } Opt;
    Opt opts[10];
    int n = 0;
    char label[128];
    const ItemDef *w = current_weapon(g);

    snprintf(label, sizeof label, "Attack (%d AP) - %s", attack_ap(g, 0),
             w ? w->name : "unarmed");
    opts[n].label = strdup(label);
    opts[n++].code = 1;

    if (!(w && has_trait(&g->p, TR_FAST_SHOT))) {
      snprintf(label, sizeof label, "Aimed shot (%d AP)", attack_ap(g, 1));
      opts[n].label = strdup(label);
      opts[n++].code = 2;
    }
    if (w && w->burst > 0) {
      snprintf(label, sizeof label, "Burst fire (%d AP, %d rounds)", burst_ap(g), w->burst);
      opts[n].label = strdup(label);
      opts[n++].code = 3;
    }
    opts[n].label = strdup("Move closer (1 AP per hex)");
    opts[n++].code = 4;
    opts[n].label = strdup("Move away (1 AP per hex)");
    opts[n++].code = 5;
    opts[n].label = strdup("Reload (2 AP)");
    opts[n++].code = 6;
    opts[n].label = strdup("Use an item");
    opts[n++].code = 7;
    opts[n].label = strdup("End turn");
    opts[n++].code = 8;
    if (g->combat.can_flee) {
      opts[n].label = strdup("Flee");
      opts[n++].code = 9;
    }

    ui_blank();
    for (int i = 0; i < n; i++) ui_menu_item(i + 1, "%s", opts[i].label);

    int pick = ui_ask_number("> ", n);
    for (int i = 0; i < n; i++) free((void *)opts[i].label);
    if (pick < 0) {
      g->combat.ap = 0;
      g->in_combat = 0;
      g->last_ending = 5;
      g->finished = 1;
      return;
    }
    if (pick == 0) {
      g->combat.ap = 0;
      return;
    }

    int code = opts[pick - 1].code;
    switch (code) {
      case 1: player_attack(g, 0, 0); break;
      case 2: {
        ui_blank();
        for (int i = 0; i < AIM_COUNT; i++)
          ui_menu_item(i + 1, "%s (%+d%% to hit, +%d crit)", AIM_SPOTS[i].name,
                       AIM_SPOTS[i].penalty, AIM_SPOTS[i].crit);
        int spot = ui_ask_number("Aim where? (0 cancel): ", AIM_COUNT);
        if (spot > 0) player_attack(g, 1, spot - 1);
        break;
      }
      case 3: player_burst(g); break;
      case 4: player_move(g, 1); break;
      case 5: player_move(g, 0); break;
      case 6: player_reload(g); break;
      case 7: combat_use_item(g); break;
      case 8: g->combat.ap = 0; break;
      case 9: {
        int chance = dice_clampi(40 + g->p.s.agility * 4, 20, 90);
        if (dice_chance(chance)) {
          ui_event("info", "You break away and run.");
          g->in_combat = 0;
          g->combat.ap = 0;
          if (g->combat.on_flee) g->combat.on_flee(g);
          return;
        }
        ui_event("bad", "You cannot get away. They are faster than you.");
        g->combat.ap = 0;
        break;
      }
      default: break;
    }
  }
}

int combat_start(Game *g, const EnemyDef **defs, int count, int distance,
                 void (*on_win)(Game *)) {
  memset(&g->combat, 0, sizeof g->combat);
  g->combat.n = count > MAX_ENEMIES ? MAX_ENEMIES : count;
  for (int i = 0; i < g->combat.n; i++) {
    g->combat.enemies[i].def = defs[i];
    g->combat.enemies[i].hp = defs[i]->hp;
    g->combat.enemies[i].max_hp = defs[i]->hp;
    g->combat.enemies[i].alive = 1;
  }
  g->combat.distance = distance < 1 ? 1 : distance;
  g->combat.round = 1;
  Derived d;
  derived_stats(&g->p, &d);
  g->combat.ap = d.ap;
  g->combat.can_flee = 1;
  g->combat.on_win = on_win;
  g->in_combat = 1;
  ui_blank();
  ui_event("combat", "Combat! %d hostile%s at %d hexes.",
           g->combat.n, g->combat.n == 1 ? "" : "s", g->combat.distance);
  return 1;
}

void combat_run(Game *g) {
  while (g->in_combat) {
    if (g->p.hp <= 0) {
      g->in_combat = 0;
      g->game_over = OVER_DEATH;
      break;
    }
    if (alive_count(g) == 0) {
      combat_victory(g);
      break;
    }
    player_phase(g);
    if (!g->in_combat) break;
    if (g->p.hp <= 0 || alive_count(g) == 0) continue;
    enemy_phase(g);
    if (g->p.hp <= 0) {
      g->in_combat = 0;
      break;
    }
    if (alive_count(g) == 0) continue;
    g->combat.round++;
    Derived d;
    derived_stats(&g->p, &d);
    g->combat.ap = d.ap;
  }
  sync_player(g);
}
