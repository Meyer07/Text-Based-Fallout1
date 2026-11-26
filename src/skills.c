#include "skills.h"

const SkillInfo SKILL_TABLE[SK_COUNT] = {
  [SK_SMALL_GUNS] = { "Small Guns", "Pistols, rifles, shotguns and SMGs.", 1 },
  [SK_BIG_GUNS] = { "Big Guns", "Miniguns, rocket launchers and flamers.", 1 },
  [SK_ENERGY] = { "Energy Weapons", "Laser and plasma weapons.", 1 },
  [SK_UNARMED] = { "Unarmed", "Fists, knuckles and power fists.", 1 },
  [SK_MELEE] = { "Melee Weapons", "Knives, spears and blunt objects.", 1 },
  [SK_THROWING] = { "Throwing", "Hurled weapons and grenades.", 1 },
  [SK_FIRSTAID] = { "First Aid", "Patches you up in the field.", 0 },
  [SK_DOCTOR] = { "Doctor", "Treats crippled limbs and serious wounds.", 0 },
  [SK_SNEAK] = { "Sneak", "Moving without being seen or heard.", 0 },
  [SK_LOCKPICK] = { "Lockpick", "Opening locks without the key.", 0 },
  [SK_STEAL] = { "Steal", "Taking what is not yours, quietly.", 0 },
  [SK_TRAPS] = { "Traps", "Finding, disarming and setting explosives.", 0 },
  [SK_SCIENCE] = { "Science", "Computers, medicine and pre-war theory.", 0 },
  [SK_REPAIR] = { "Repair", "Making broken machines work again.", 0 },
  [SK_SPEECH] = { "Speech", "Talking people into and out of things.", 0 },
  [SK_BARTER] = { "Barter", "Getting a better price, buying and selling.", 0 },
  [SK_GAMBLING] = { "Gambling", "Cards, dice and other ways to lose caps.", 0 },
  [SK_OUTDOORSMAN] = { "Outdoorsman", "Travel, tracking and avoiding ambushes.", 0 },
};

const char *skill_name(int id) {
  if (id < 0 || id >= SK_COUNT) return "?";
  return SKILL_TABLE[id].name;
}

int skill_is_combat(int id) {
  if (id < 0 || id >= SK_COUNT) return 0;
  return SKILL_TABLE[id].combat;
}
