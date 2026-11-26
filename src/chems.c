#include "game.h"
#include "dice.h"
#include "ui.h"

#include <string.h>

const char *chem_name(int chem) {
  switch (chem) {
    case CHEM_JET: return "Jet";
    case CHEM_PSYCHO: return "Psycho";
    case CHEM_BUFFOUT: return "Buffout";
    case CHEM_MENTATS: return "Mentats";
    case CHEM_RADX: return "Rad-X";
    default: return "nothing";
  }
}

int chem_duration(int chem) {
  switch (chem) {
    case CHEM_JET: return 4;
    case CHEM_PSYCHO: return 6;
    case CHEM_BUFFOUT: return 6;
    case CHEM_MENTATS: return 6;
    case CHEM_RADX: return 8;
    default: return 0;
  }
}

static void add_special(Player *p, int stat, int delta) {
  int value = special_get(&p->s, stat) + delta;
  if (value < 1) value = 1;
  if (value > 15) value = 15;
  special_set(&p->s, stat, value);
}

static int withdraw_stat(int chem, int *delta) {
  switch (chem) {
    case CHEM_JET: *delta = -1; return 5;       /* agility */
    case CHEM_PSYCHO: *delta = -1; return 2;    /* endurance */
    case CHEM_BUFFOUT: *delta = -1; return 0;   /* strength */
    case CHEM_MENTATS: *delta = -1; return 4;   /* intelligence */
    default: *delta = 0; return -1;
  }
}

static void apply_withdraw(Game *g, int chem) {
  if (chem <= CHEM_NONE || chem >= CHEM_COUNT) return;
  if (g->p.withdraw_active[chem]) return;
  int delta = 0;
  int stat = withdraw_stat(chem, &delta);
  if (stat < 0) return;
  g->p.withdraw_active[chem] = 1;
  g->p.withdraw_stat[stat] += delta;
  add_special(&g->p, stat, delta);
  ui_event("bad", "The %s withdrawal sets in. You feel smaller, slower, less yourself.",
           chem_name(chem));
}

static void suppress_withdraw(Game *g, int chem) {
  if (!g->p.withdraw_active[chem]) return;
  int delta = 0;
  int stat = withdraw_stat(chem, &delta);
  if (stat >= 0) {
    g->p.withdraw_stat[stat] -= delta;
    add_special(&g->p, stat, -delta);
  }
  g->p.withdraw_active[chem] = 0;
  ui_event("info", "The %s takes the edge off. The withdrawal backs off for now.",
           chem_name(chem));
}

static void clear_active(Game *g, int apply_withdrawal) {
  if (g->p.chem == CHEM_NONE) return;
  int chem = g->p.chem;
  for (int i = 0; i < 7; i++) {
    if (g->p.chem_stat[i])
      add_special(&g->p, i, -g->p.chem_stat[i]);
    g->p.chem_stat[i] = 0;
  }
  g->p.chem_ap = 0;
  g->p.chem_damage = 0;
  g->p.chem_dr = 0;
  g->p.chem_rad_resist = 0;
  g->p.chem = CHEM_NONE;
  g->p.chem_until = 0;
  if (apply_withdrawal && g->p.addicted[chem])
    apply_withdraw(g, chem);
}

void chem_update(Game *g) {
  if (g->p.chem == CHEM_NONE) return;
  long now = (long)g->day * 24 + g->hour;
  if (now < g->p.chem_until) return;
  int chem = g->p.chem;
  clear_active(g, 1);
  ui_event("info", "The %s wears off.", chem_name(chem));
  sync_player(g);
}

void chem_use(Game *g, int chem, int addiction_chance) {
  if (chem <= CHEM_NONE || chem >= CHEM_COUNT) return;
  chem_update(g);

  if (g->p.chem != CHEM_NONE)
    clear_active(g, 1);
  if (g->p.addicted[chem])
    suppress_withdraw(g, chem);

  g->p.chem = chem;
  g->p.chem_until = (long)g->day * 24 + g->hour + chem_duration(chem);

  switch (chem) {
    case CHEM_JET:
      g->p.chem_ap = 2;
      if (g->in_combat) g->combat.ap += 2;
      ui_event("good", "The Jet hits behind your eyes. +2 AP for %d hours.",
               chem_duration(chem));
      break;
    case CHEM_PSYCHO:
      g->p.chem_dr = 15;
      g->p.chem_damage = 2;
      ui_event("good", "Psycho tightens everything. +15 damage resistance, +2 damage "
                        "for %d hours.", chem_duration(chem));
      break;
    case CHEM_BUFFOUT:
      g->p.chem_stat[0] += 2;
      g->p.chem_stat[2] += 1;
      add_special(&g->p, 0, 2);
      add_special(&g->p, 2, 1);
      ui_event("good", "Buffout floods your muscles. +2 ST, +1 EN for %d hours.",
               chem_duration(chem));
      break;
    case CHEM_MENTATS:
      g->p.chem_stat[4] += 2;
      g->p.chem_stat[3] += 1;
      add_special(&g->p, 4, 2);
      add_special(&g->p, 3, 1);
      ui_event("good", "Mentats make the world click into focus. +2 IN, +1 CH for %d hours.",
               chem_duration(chem));
      break;
    case CHEM_RADX:
      g->p.chem_rad_resist = 25;
      ui_event("good", "Rad-X settles in your gut. +25 rad resistance for %d hours.",
               chem_duration(chem));
      break;
    default:
      break;
  }

  if (addiction_chance > 0 && !g->p.addicted[chem] &&
      dice_roll(100) <= addiction_chance) {
    g->p.addicted[chem] = 1;
    ui_event("bad", "You are addicted to %s. You will pay for this later.",
             chem_name(chem));
  }
  sync_player(g);
}

void chem_cure_all(Game *g) {
  int cured = 0;
  for (int i = 0; i < CHEM_COUNT; i++)
    if (g->p.addicted[i]) cured++;
  clear_active(g, 0);
  for (int i = 0; i < 7; i++) {
    if (g->p.withdraw_stat[i])
      add_special(&g->p, i, -g->p.withdraw_stat[i]);
    g->p.withdraw_stat[i] = 0;
  }
  memset(g->p.withdraw_active, 0, sizeof g->p.withdraw_active);
  memset(g->p.addicted, 0, sizeof g->p.addicted);
  sync_player(g);
  if (cured > 0)
    ui_event("good", "The treatment flushes the chems out. The cravings fade, slowly.");
}

int chem_addicted_count(const Game *g) {
  int count = 0;
  for (int i = 0; i < CHEM_COUNT; i++)
    if (g->p.addicted[i]) count++;
  return count;
}

void chem_apply_rads(Game *g, int rads) {
  if (rads <= 0) return;
  Derived d;
  derived_stats(&g->p, &d);
  int gain = rads * (100 - d.rad_resist) / 100;
  if (gain < 1) gain = 1;
  g->p.rads += gain;
  ui_event("bad", "Radiation seeps in: +%d rads.", gain);
}
