#ifndef TRAITS_H
#define TRAITS_H

typedef enum {
  TR_FAST_METABOLISM, TR_BRUISER, TR_SMALL_FRAME, TR_BLOODY_MESS, TR_FINESSE,
  TR_KAMIKAZE, TR_HEAVY_HANDED, TR_FAST_SHOT, TR_ONE_HANDER, TR_GOOD_NATURED,
  TRAIT_COUNT
} TraitId;

typedef struct {
  const char *name;
  const char *desc;
} TraitDef;

extern const TraitDef TRAIT_TABLE[TRAIT_COUNT];

const char *trait_name(int id);
const char *trait_desc(int id);
int trait_skill_bonus(const int *traits, int nt_traits, int skill);

#endif
