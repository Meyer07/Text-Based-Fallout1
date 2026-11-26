#include "traits.h"
#include "skills.h"

const TraitDef TRAIT_TABLE[TRAIT_COUNT] = {
  [TR_FAST_METABOLISM] = {
    "Fast Metabolism",
    "Healing rate +2, but radiation and poison resistance are halved.",
  },
  [TR_BRUISER] = {
    "Bruiser",
    "+2 Strength, -2 Action Points. Big and slow.",
  },
  [TR_SMALL_FRAME] = {
    "Small Frame",
    "+1 Agility, but carry weight becomes 25 + 15 x Strength.",
  },
  [TR_BLOODY_MESS] = {
    "Bloody Mess",
    "+5% damage dealt. Also, the wasteland gets messier when you win.",
  },
  [TR_FINESSE] = {
    "Finesse",
    "+10% critical chance. Precise, not brutal.",
  },
  [TR_KAMIKAZE] = {
    "Kamikaze",
    "+5 Sequence, -2 Armor Class. You act first and get hit more.",
  },
  [TR_HEAVY_HANDED] = {
    "Heavy Handed",
    "+4 melee damage, -10% critical chance. Subtlety is for other people.",
  },
  [TR_FAST_SHOT] = {
    "Fast Shot",
    "Ranged attacks cost 1 less AP, but you cannot make aimed shots.",
  },
  [TR_ONE_HANDER] = {
    "One Hander",
    "+10% accuracy with one-handed weapons, -10% with two-handed weapons.",
  },
  [TR_GOOD_NATURED] = {
    "Good Natured",
    "+10 to First Aid, Doctor, Speech and Barter; -10 to all combat skills.",
  },
};

const char *trait_name(int id) {
  if (id < 0 || id >= TRAIT_COUNT) return "?";
  return TRAIT_TABLE[id].name;
}

const char *trait_desc(int id) {
  if (id < 0 || id >= TRAIT_COUNT) return "";
  return TRAIT_TABLE[id].desc;
}

int trait_skill_bonus(const int *traits, int nt_traits, int skill) {
  int found = 0;
  for (int i = 0; i < nt_traits; i++)
    if (traits[i] == TR_GOOD_NATURED) found = 1;
  if (!found) return 0;

  switch (skill) {
    case SK_FIRSTAID:
    case SK_DOCTOR:
    case SK_SPEECH:
    case SK_BARTER:
      return 10;
    case SK_SMALL_GUNS:
    case SK_BIG_GUNS:
    case SK_ENERGY:
    case SK_UNARMED:
    case SK_MELEE:
    case SK_THROWING:
      return -10;
    default:
      return 0;
  }
}
