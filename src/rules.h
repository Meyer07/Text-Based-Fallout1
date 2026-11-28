#ifndef RULES_H
#define RULES_H

#include "player.h"

typedef struct {
  const char *name;
  int edge;
  const char *desc;
} DifficultyDef;

#define DIFF_EASY 0
#define DIFF_NORMAL 1
#define DIFF_HARD 2
#define DIFF_COUNT 3

extern const DifficultyDef DIFFICULTY_TABLE[DIFF_COUNT];
int difficulty_edge(int difficulty);

typedef struct {
  int max_hp;
  int ap;
  int ac;
  int carry;
  int melee_damage;
  int sequence;
  int healing_rate;
  int crit_chance;
  int skill_points;
  int rad_resist;
  int poison_resist;
} Derived;

int special_get(const Special *s, int index);
void special_set(Special *s, int index, int value);
int base_skill(int skill, const Special *s);
int skill_value(const Player *p, int skill);
int has_trait(const Player *p, int trait);
int player_has_perk(const Player *p, int perk);
int effective_strength(const Player *p);
int effective_endurance(const Player *p);
void derived_stats(const Player *p, Derived *out);
int xp_for_level(int level);
int level_from_xp(int xp);
int hp_gain_per_level(int endurance);
int carried_weight(const Player *p);
int total_weight(const Player *p);
int skill_check(const Player *p, int skill, int modifier);
const char *cripple_name(int limb);

#endif
