#include "rules.h"
#include "dice.h"

#include <stdio.h>

const DifficultyDef DIFFICULTY_TABLE[DIFF_COUNT] = {
  { "Easy", 25,
    "your attacks +25 to hit and +25% damage, incoming attacks -25 and -25%" },
  { "Normal", 15,
    "your attacks +15 to hit and +15% damage, incoming attacks -15 and -15%" },
  { "Hard", 5,
    "your attacks +5 to hit and +5% damage, incoming attacks -5 and -5%" },
};

int difficulty_edge(int difficulty) {
  if (difficulty < 0 || difficulty >= DIFF_COUNT) difficulty = DIFF_NORMAL;
  return DIFFICULTY_TABLE[difficulty].edge;
}

int special_get(const Special *s, int index) {
  switch (index) {
    case 0: return s->strength;
    case 1: return s->perception;
    case 2: return s->endurance;
    case 3: return s->charisma;
    case 4: return s->intelligence;
    case 5: return s->agility;
    case 6: return s->luck;
    default: return 0;
  }
}

void special_set(Special *s, int index, int value) {
  switch (index) {
    case 0: s->strength = value; break;
    case 1: s->perception = value; break;
    case 2: s->endurance = value; break;
    case 3: s->charisma = value; break;
    case 4: s->intelligence = value; break;
    case 5: s->agility = value; break;
    case 6: s->luck = value; break;
    default: break;
  }
}

int base_skill(int skill, const Special *s) {
  switch (skill) {
    case SK_SMALL_GUNS: return 5 + 4 * s->agility;
    case SK_BIG_GUNS: return 2 + 2 * s->agility;
    case SK_ENERGY: return 2 + 2 * s->agility;
    case SK_UNARMED: return 30 + 2 * (s->agility + s->strength);
    case SK_MELEE: return 20 + 2 * (s->agility + s->strength);
    case SK_THROWING: return 4 * s->agility;
    case SK_FIRSTAID: return 2 * (s->perception + s->intelligence);
    case SK_DOCTOR: return 5 + (s->perception + s->intelligence);
    case SK_SNEAK: return 5 + 3 * s->agility;
    case SK_LOCKPICK: return 10 + (s->perception + s->agility);
    case SK_STEAL: return 3 * s->agility;
    case SK_TRAPS: return 10 + (s->perception + s->agility);
    case SK_SCIENCE: return 4 * s->intelligence;
    case SK_REPAIR: return 3 * s->intelligence;
    case SK_SPEECH: return 5 * s->charisma;
    case SK_BARTER: return 4 * s->charisma;
    case SK_GAMBLING: return 5 * s->luck;
    case SK_OUTDOORSMAN: return 2 * (s->endurance + s->intelligence);
    default: return 0;
  }
}

int has_trait(const Player *p, int trait) {
  for (int i = 0; i < p->ntraits; i++)
    if (p->traits[i] == trait) return 1;
  return 0;
}

int player_has_perk(const Player *p, int perk) { return perk_rank(p, perk) > 0; }

int skill_value(const Player *p, int skill) {
  if (skill < 0 || skill >= SK_COUNT) return 0;
  int value = p->skills[skill];
  for (int i = 0; i < PERK_COUNT; i++) {
    int rank = p->perks[i];
    if (rank <= 0) continue;
    const PerkDef *def = &PERK_TABLE[i];
    if (def->bonus_skill1 == skill) value += def->bonus_amount * rank;
    if (def->bonus_skill2 == skill) value += def->bonus_amount * rank;
  }
  if (value < 0) value = 0;
  if (value > 200) value = 200;
  return value;
}

int effective_strength(const Player *p) {
  int value = p->s.strength;
  if (p->armor >= 0 && ITEMS[p->armor].strength_bonus) {
    value += ITEMS[p->armor].strength_bonus;
    if (value > 10) value = 10;
  }
  return value;
}

int effective_endurance(const Player *p) {
  int value = p->s.endurance - p->rads / 50;
  return value < 1 ? 1 : value;
}

void derived_stats(const Player *p, Derived *out) {
  int st = p->s.strength;
  if (p->armor >= 0 && ITEMS[p->armor].strength_bonus) {
    st += ITEMS[p->armor].strength_bonus;
    if (st > 10) st = 10;
  }
  int en = effective_endurance(p);
  int luck = p->s.luck;
  int ag = p->s.agility;

  int lifegiver = perk_rank(p, P_LIFEGIVER);
  double hp = 15 + st + 2 * en + lifegiver * 4.0 * p->level + p->hp_bonus;
  out->max_hp = (int)hp;
  if (out->max_hp < 1) out->max_hp = 1;

  int ap = 5 + ag / 2 + perk_rank(p, P_ACTION_BOY) + p->chem_ap;
  if (has_trait(p, TR_BRUISER)) ap -= 2;
  out->ap = ap < 2 ? 2 : ap;

  int ac = ag + perk_rank(p, P_DODGER) * 5;
  if (p->armor >= 0) ac += ITEMS[p->armor].ac;
  if (has_trait(p, TR_KAMIKAZE)) ac -= 2;
  out->ac = ac < 0 ? 0 : ac;

  if (has_trait(p, TR_SMALL_FRAME)) out->carry = 25 + 15 * st;
  else out->carry = 25 + 25 * st;
  out->carry += perk_rank(p, P_STRONG_BACK) * 50;

  out->melee_damage = st - 5;
  if (out->melee_damage < 0) out->melee_damage = 0;
  if (has_trait(p, TR_HEAVY_HANDED)) out->melee_damage += 4;
  out->melee_damage += perk_rank(p, P_BONUS_HTD) * 2;

  out->sequence = 2 * p->s.perception + (has_trait(p, TR_KAMIKAZE) ? 5 : 0);

  out->healing_rate = en / 3;
  if (out->healing_rate < 1) out->healing_rate = 1;
  if (has_trait(p, TR_FAST_METABOLISM)) out->healing_rate += 2;

  int crit = luck + perk_rank(p, P_MORE_CRIT) * 5;
  if (has_trait(p, TR_FINESSE)) crit += 10;
  if (has_trait(p, TR_HEAVY_HANDED)) crit -= 10;
  if (crit < 0) crit = 0;
  if (crit > 95) crit = 95;
  out->crit_chance = crit;

  out->skill_points = 5 + 2 * p->s.intelligence + perk_rank(p, P_EDUCATED) * 2;

  int rad = 2 * en + perk_rank(p, P_RAD_RES) * 15 + p->chem_rad_resist;
  int poison = 5 * en + perk_rank(p, P_SNAKEATER) * 25;
  if (has_trait(p, TR_FAST_METABOLISM)) { rad /= 2; poison /= 2; }
  out->rad_resist = rad > 95 ? 95 : rad;
  out->poison_resist = poison > 95 ? 95 : poison;
}

int xp_for_level(int level) { return (1000 * (level - 1) * level) / 2; }

int level_from_xp(int xp) {
  int level = 1;
  while (level < 21 && xp >= xp_for_level(level + 1)) level++;
  return level;
}

int hp_gain_per_level(int endurance) { return 2 + endurance / 2; }

int carried_weight(const Player *p) {
  int total = 0;
  for (int i = 0; i < p->ninv; i++) {
    const ItemDef *def = &ITEMS[p->inv[i].item];
    if (def->type == IT_AMMO) continue;
    total += def->weight * p->inv[i].qty;
  }
  return total;
}

int total_weight(const Player *p) { return carried_weight(p); }

int skill_check(const Player *p, int skill, int modifier) {
  int target = skill_value(p, skill) + modifier;
  if (target < 5) target = 5;
  if (target > 95) target = 95;
  return dice_roll(100) <= target;
}

const char *cripple_name(int limb) {
  switch (limb) {
    case LIMB_LEFT_ARM: return "left arm";
    case LIMB_RIGHT_ARM: return "right arm";
    case LIMB_LEFT_LEG: return "left leg";
    case LIMB_RIGHT_LEG: return "right leg";
    default: return "limb";
  }
}
