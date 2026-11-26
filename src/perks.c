#include "perks.h"
#include "player.h"

const PerkDef PERK_TABLE[PERK_COUNT] = {
  [P_ACTION_BOY] = {
    "Action Boy", "+1 Action Point per rank.", 2, 3, 5 /* agility */, 5,
    -1, 0, -1, -1, 0,
  },
  [P_AWARENESS] = {
    "Awareness", "You see enemy health, armor class and damage resistance in combat.",
    1, 3, 1 /* perception */, 5, -1, 0, -1, -1, 0,
  },
  [P_BONUS_HTD] = {
    "Bonus HtH Damage", "+2 melee and unarmed damage per rank.", 3, 3,
    5 /* agility */, 6, -1, 0, -1, -1, 0,
  },
  [P_BONUS_ROF] = {
    "Bonus Rate of Fire", "Ranged attacks cost 1 less Action Point.",
    1, 6, 5 /* agility */, 6, -1, 0, -1, -1, 0,
  },
  [P_BETTER_CRIT] = {
    "Better Criticals", "+20 to critical effect rolls.",
    1, 9, 6 /* luck */, 6, -1, 0, -1, -1, 0,
  },
  [P_TOUGHNESS] = {
    "Toughness", "+10% damage resistance per rank.", 2, 3,
    2 /* endurance */, 6, -1, 0, -1, -1, 0,
  },
  [P_LIFEGIVER] = {
    "Lifegiver", "+4 maximum HP per level, per rank.", 3, 3,
    2 /* endurance */, 4, -1, 0, -1, -1, 0,
  },
  [P_MORE_CRIT] = {
    "More Criticals", "+5% critical chance per rank.", 3, 3,
    6 /* luck */, 6, -1, 0, -1, -1, 0,
  },
  [P_NIGHT_VISION] = {
    "Night Vision", "Ignore darkness penalties in combat.", 1, 3,
    1 /* perception */, 3, -1, 0, -1, -1, 0,
  },
  [P_PATHFINDER] = {
    "Pathfinder", "World map travel takes 25% less time.", 1, 6,
    2 /* endurance */, 6, -1, 0, -1, -1, 0,
  },
  [P_QUICK_POCKETS] = {
    "Quick Pockets", "Using items in combat costs no Action Points.", 1, 3,
    5 /* agility */, 5, -1, 0, -1, -1, 0,
  },
  [P_SWIFT_LEARNER] = {
    "Swift Learner", "+5% experience gained per rank.", 3, 3,
    4 /* intelligence */, 4, -1, 0, -1, -1, 0,
  },
  [P_EDUCATED] = {
    "Educated", "+2 skill points per level, per rank.", 3, 3,
    4 /* intelligence */, 6, -1, 0, -1, -1, 0,
  },
  [P_MEDIC] = {
    "Medic", "+10 to First Aid and Doctor.", 1, 3,
    1 /* perception */, 4, 4 /* intelligence */, 4,
    SK_FIRSTAID, SK_DOCTOR, 10,
  },
  [P_SALESMAN] = {
    "Salesman", "+10 to Barter. Merchants like you more than they should.", 1, 3,
    3 /* charisma */, 5, -1, 0, SK_BARTER, -1, 10,
  },
  [P_MR_FIXIT] = {
    "Mr. Fixit", "+10 to Science and Repair.", 1, 3,
    4 /* intelligence */, 6, -1, 0, SK_SCIENCE, SK_REPAIR, 10,
  },
  [P_SILENT_RUN] = {
    "Silent Running", "+10 to Sneak.", 1, 3,
    5 /* agility */, 6, -1, 0, SK_SNEAK, -1, 10,
  },
  [P_HARMLESS] = {
    "Harmless", "+10 to Steal. You have an honest face.", 1, 3,
    3 /* charisma */, 6, -1, 0, SK_STEAL, -1, 10,
  },
  [P_CULT] = {
    "Cult of Personality", "+10 to Speech.", 1, 3,
    3 /* charisma */, 6, -1, 0, SK_SPEECH, -1, 10,
  },
  [P_FORTUNE] = {
    "Fortune Finder", "Find significantly more caps on defeated enemies.", 1, 3,
    6 /* luck */, 6, -1, 0, -1, -1, 0,
  },
  [P_STRONG_BACK] = {
    "Strong Back", "+50 carry weight.", 1, 3,
    0 /* strength */, 6, 2 /* endurance */, 6, -1, -1, 0,
  },
  [P_RAD_RES] = {
    "Rad Resistance", "+15 radiation resistance per rank.", 2, 3,
    2 /* endurance */, 6, -1, 0, -1, -1, 0,
  },
  [P_SNAKEATER] = {
    "Snakeater", "+25 poison resistance per rank.", 2, 3,
    2 /* endurance */, 3, -1, 0, -1, -1, 0,
  },
  [P_DODGER] = {
    "Dodger", "+5 Armor Class.", 1, 3,
    5 /* agility */, 6, -1, 0, -1, -1, 0,
  },
  [P_SHARPSHOOTER] = {
    "Sharpshooter", "Halve the accuracy penalty for shooting beyond a weapon's range.",
    1, 3, 1 /* perception */, 6, -1, 0, -1, -1, 0,
  },
  [P_TAG] = {
    "Tag!", "Pick any skill and add 20 points to it immediately.", 1, 12,
    -1, 0, -1, 0, -1, -1, 0,
  },
};

int perk_rank(const Player *p, int perk) {
  if (!p || perk < 0 || perk >= PERK_COUNT) return 0;
  return p->perks[perk];
}

int perk_available(const Player *p, int perk) {
  if (!p || perk < 0 || perk >= PERK_COUNT) return 0;
  const PerkDef *def = &PERK_TABLE[perk];
  if (perk_rank(p, perk) >= def->max_rank) return 0;
  if (p->level < def->min_level) return 0;
  if (def->req_stat >= 0) {
    int value = 0;
    switch (def->req_stat) {
      case 0: value = p->s.strength; break;
      case 1: value = p->s.perception; break;
      case 2: value = p->s.endurance; break;
      case 3: value = p->s.charisma; break;
      case 4: value = p->s.intelligence; break;
      case 5: value = p->s.agility; break;
      case 6: value = p->s.luck; break;
    }
    if (value < def->req_val) return 0;
  }
  if (def->req_stat2 >= 0) {
    int value = 0;
    switch (def->req_stat2) {
      case 0: value = p->s.strength; break;
      case 1: value = p->s.perception; break;
      case 2: value = p->s.endurance; break;
      case 3: value = p->s.charisma; break;
      case 4: value = p->s.intelligence; break;
      case 5: value = p->s.agility; break;
      case 6: value = p->s.luck; break;
    }
    if (value < def->req_val2) return 0;
  }
  return 1;
}

const char *perk_name(int id) {
  if (id < 0 || id >= PERK_COUNT) return "?";
  return PERK_TABLE[id].name;
}
