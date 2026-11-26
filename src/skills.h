#ifndef SKILLS_H
#define SKILLS_H

typedef enum {
  SK_SMALL_GUNS, SK_BIG_GUNS, SK_ENERGY, SK_UNARMED, SK_MELEE, SK_THROWING,
  SK_FIRSTAID, SK_DOCTOR, SK_SNEAK, SK_LOCKPICK, SK_STEAL, SK_TRAPS,
  SK_SCIENCE, SK_REPAIR, SK_SPEECH, SK_BARTER, SK_GAMBLING, SK_OUTDOORSMAN,
  SK_COUNT
} SkillId;

typedef struct {
  const char *name;
  const char *desc;
  int combat;
} SkillInfo;

extern const SkillInfo SKILL_TABLE[SK_COUNT];

const char *skill_name(int id);
int skill_is_combat(int id);

#endif
