#ifndef PERKS_H
#define PERKS_H

#include "skills.h"

struct Player;

typedef enum {
  P_ACTION_BOY, P_AWARENESS, P_BONUS_HTD, P_BONUS_ROF, P_BETTER_CRIT,
  P_TOUGHNESS, P_LIFEGIVER, P_MORE_CRIT, P_NIGHT_VISION, P_PATHFINDER,
  P_QUICK_POCKETS, P_SWIFT_LEARNER, P_EDUCATED, P_MEDIC, P_SALESMAN,
  P_MR_FIXIT, P_SILENT_RUN, P_HARMLESS, P_CULT, P_FORTUNE,
  P_STRONG_BACK, P_RAD_RES, P_SNAKEATER, P_DODGER, P_SHARPSHOOTER, P_TAG,
  PERK_COUNT
} PerkId;

typedef struct {
  const char *name;
  const char *desc;
  int max_rank;
  int min_level;
  int req_stat;      /* special index or -1 */
  int req_val;
  int req_stat2;
  int req_val2;
  int bonus_skill1;
  int bonus_skill2;
  int bonus_amount;
} PerkDef;

extern const PerkDef PERK_TABLE[PERK_COUNT];

int perk_rank(const struct Player *p, int perk);
int perk_available(const struct Player *p, int perk);
const char *perk_name(int id);

#endif
