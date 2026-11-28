#include "items.h"

#include <string.h>

const ItemDef ITEMS[ITEM_COUNT] = {
  /* ------------------------------------------------------------- melee & unarmed */
  [I_KNIFE] = {
    .id = "knife", .name = "combat knife", .type = IT_WEAPON, .skill = SK_MELEE,
    .dmg_min = 1, .dmg_max = 6, .ap = 3, .range = 1, .weight = 1, .value = 40,
    .desc = "A short, well-worn blade. Better than bare hands, barely.",
  },
  [I_SPEAR] = {
    .id = "spear", .name = "spear", .type = IT_WEAPON, .skill = SK_MELEE,
    .dmg_min = 3, .dmg_max = 10, .ap = 3, .range = 2, .weight = 4, .value = 60,
    .min_strength = 3,
    .desc = "A fire-hardened shaft with a scrap-metal point.",
  },
  [I_SLEDGE] = {
    .id = "sledgehammer", .name = "sledgehammer", .type = IT_WEAPON, .skill = SK_MELEE,
    .dmg_min = 4, .dmg_max = 12, .ap = 4, .range = 2, .weight = 12, .value = 120,
    .min_strength = 5,
    .desc = "Heavy, blunt, and honest about what it is for.",
  },
  [I_RIPPER] = {
    .id = "ripper", .name = "ripper", .type = IT_WEAPON, .skill = SK_MELEE,
    .dmg_min = 12, .dmg_max = 22, .ap = 4, .range = 1, .weight = 5, .value = 1200,
    .min_strength = 4,
    .desc = "A chainsaw blade reshaped into a hand weapon. It hums when you hold it.",
  },
  [I_POWERFIST] = {
    .id = "powerfist", .name = "power fist", .type = IT_WEAPON, .skill = SK_UNARMED,
    .dmg_min = 12, .dmg_max = 24, .ap = 4, .range = 1, .weight = 8, .value = 800,
    .min_strength = 5,
    .desc = "A pneumatic gauntlet that turns a punch into a small industrial accident.",
  },
  [I_KNUCKLES] = {
    .id = "brassknuckles", .name = "brass knuckles", .type = IT_WEAPON, .skill = SK_UNARMED,
    .dmg_min = 2, .dmg_max = 8, .ap = 3, .range = 1, .weight = 1, .value = 50,
    .one_handed = 1,
    .desc = "Four rings of scrap brass on a bar. Civilized violence.",
  },

  /* ------------------------------------------------------------- small guns */
  [I_PISTOL10] = {
    .id = "pistol10mm", .name = "10mm pistol", .type = IT_WEAPON, .skill = SK_SMALL_GUNS,
    .dmg_min = 5, .dmg_max = 12, .ap = 5, .aimed_ap = 6, .range = 12,
    .ammo = I_AMMO10, .mag = 12, .weight = 3, .value = 200, .one_handed = 1,
    .desc = "The wasteland standard. Reliable, unglamorous, and everywhere.",
  },
  [I_PISTOL223] = {
    .id = "pistol223", .name = ".223 pistol", .type = IT_WEAPON, .skill = SK_SMALL_GUNS,
    .dmg_min = 15, .dmg_max = 25, .ap = 5, .aimed_ap = 6, .range = 20,
    .ammo = I_AMMO223, .mag = 5, .weight = 3, .value = 1000, .one_handed = 1,
    .desc = "A hunting pistol that kicks like a mule and sounds like a cannon.",
  },
  [I_SMG] = {
    .id = "smg10mm", .name = "10mm SMG", .type = IT_WEAPON, .skill = SK_SMALL_GUNS,
    .dmg_min = 5, .dmg_max = 12, .ap = 6, .range = 10, .burst = 5,
    .ammo = I_AMMO10, .mag = 30, .weight = 9, .value = 900, .two_handed = 1,
    .desc = "A stubby submachine gun, accurate enough at conversational distance.",
  },
  [I_SHOTGUN] = {
    .id = "shotgun", .name = "combat shotgun", .type = IT_WEAPON, .skill = SK_SMALL_GUNS,
    .dmg_min = 15, .dmg_max = 25, .ap = 5, .aimed_ap = 6, .range = 10,
    .ammo = I_SHELLS, .mag = 12, .weight = 10, .value = 1000,
    .two_handed = 1, .min_strength = 5,
    .desc = "A pump shotgun with a drum magazine. Room-clearing equipment.",
  },
  [I_HUNTING] = {
    .id = "huntingRifle", .name = "hunting rifle", .type = IT_WEAPON, .skill = SK_SMALL_GUNS,
    .dmg_min = 8, .dmg_max = 20, .ap = 5, .aimed_ap = 6, .range = 30,
    .ammo = I_AMMO223, .mag = 10, .weight = 9, .value = 800,
    .two_handed = 1, .min_strength = 5,
    .desc = "Bolt-action, scoped, and older than the bombs.",
  },
  [I_ASSAULT] = {
    .id = "assaultRifle", .name = "assault rifle", .type = IT_WEAPON, .skill = SK_SMALL_GUNS,
    .dmg_min = 8, .dmg_max = 16, .ap = 6, .range = 25, .burst = 5,
    .ammo = I_AMMO762, .mag = 30, .weight = 12, .value = 1500,
    .two_handed = 1, .min_strength = 5,
    .desc = "Pre-war military issue, still stamped with a flag nobody remembers.",
  },

  /* ------------------------------------------------------------- big guns */
  [I_MINIGUN] = {
    .id = "minigun", .name = "minigun", .type = IT_WEAPON, .skill = SK_BIG_GUNS,
    .dmg_min = 8, .dmg_max = 11, .ap = 6, .range = 20, .burst = 10,
    .ammo = I_AMMO5, .mag = 120, .weight = 20, .value = 3000,
    .two_handed = 1, .min_strength = 7,
    .desc = "Six spinning barrels and a hunger for ammunition.",
  },
  [I_ROCKET] = {
    .id = "rocketLauncher", .name = "rocket launcher", .type = IT_WEAPON, .skill = SK_BIG_GUNS,
    .dmg_min = 20, .dmg_max = 45, .ap = 6, .range = 20,
    .ammo = I_ROCKETS, .mag = 1, .weight = 15, .value = 2500,
    .two_handed = 1, .min_strength = 6,
    .desc = "A shoulder tube for solving arguments permanently.",
  },
  [I_FLAMER] = {
    .id = "flamer", .name = "flamer", .type = IT_WEAPON, .skill = SK_BIG_GUNS,
    .dmg_min = 15, .dmg_max = 35, .ap = 6, .range = 5,
    .ammo = I_FUEL, .mag = 30, .weight = 20, .value = 2000,
    .two_handed = 1, .min_strength = 6,
    .desc = "A tank, a hose, and a pilot light. Do not smoke.",
  },

  /* ------------------------------------------------------------- energy weapons */
  [I_LASERPISTOL] = {
    .id = "laserPistol", .name = "laser pistol", .type = IT_WEAPON, .skill = SK_ENERGY,
    .dmg_min = 10, .dmg_max = 20, .ap = 5, .aimed_ap = 6, .range = 20,
    .ammo = I_CELLS, .mag = 12, .weight = 6, .value = 1400, .one_handed = 1, .pierce = 2,
    .desc = "A flashlight that ends things. Burns a neat hole through most armor.",
  },
  [I_LASERRIFLE] = {
    .id = "laserRifle", .name = "laser rifle", .type = IT_WEAPON, .skill = SK_ENERGY,
    .dmg_min = 15, .dmg_max = 30, .ap = 5, .aimed_ap = 6, .range = 35,
    .ammo = I_CELLS, .mag = 25, .weight = 12, .value = 2500,
    .two_handed = 1, .min_strength = 5, .pierce = 3,
    .desc = "A long, elegant energy weapon. Brotherhood standard issue.",
  },
  [I_PLASMA] = {
    .id = "plasmaRifle", .name = "plasma rifle", .type = IT_WEAPON, .skill = SK_ENERGY,
    .dmg_min = 18, .dmg_max = 35, .ap = 5, .aimed_ap = 6, .range = 25,
    .ammo = I_CELLS, .mag = 10, .weight = 15, .value = 3500,
    .two_handed = 1, .min_strength = 6, .pierce = 4,
    .desc = "It makes a sound like the air being torn, and then there is a hole.",
  },

  /* ------------------------------------------------------------- armor */
  [I_VAULTSUIT] = {
    .id = "vaultSuit", .name = "vault suit", .type = IT_ARMOR, .weight = 5, .value = 50,
    .desc = "Blue and yellow, with a big 13 on the back. Not subtle.",
  },
  [I_LEATHERJACKET] = {
    .id = "leatherJacket", .name = "leather jacket", .type = IT_ARMOR,
    .ac = 8, .dt = 2, .dr = 20, .weight = 10, .value = 400,
    .desc = "Scuffed leather over the vitals. Better than skin.",
  },
  [I_LEATHERARMOR] = {
    .id = "leatherArmor", .name = "leather armor", .type = IT_ARMOR,
    .ac = 15, .dt = 2, .dr = 25, .weight = 15, .value = 600,
    .desc = "Layered hides and straps. Light and quiet.",
  },
  [I_METALARMOR] = {
    .id = "metalArmor", .name = "metal armor", .type = IT_ARMOR,
    .ac = 10, .dt = 4, .dr = 30, .weight = 35, .value = 900,
    .desc = "Bolted plates over a padded frame. Heavy and obvious.",
  },
  [I_COMBATARMOR] = {
    .id = "combatArmor", .name = "combat armor", .type = IT_ARMOR,
    .ac = 20, .dt = 5, .dr = 40, .weight = 25, .value = 2000,
    .desc = "Pre-war military armor with ceramic plates still intact.",
  },
  [I_POWERARMOR] = {
    .id = "powerArmor", .name = "power armor", .type = IT_ARMOR,
    .ac = 25, .dt = 12, .dr = 50, .weight = 50, .value = 8000, .strength_bonus = 3,
    .desc = "A walking bunker. Servos whine with every step, and you feel enormous.",
  },
  [I_BOSARMOR] = {
    .id = "brotherhoodArmor", .name = "Brotherhood armor", .type = IT_ARMOR,
    .ac = 30, .dt = 13, .dr = 60, .weight = 50, .value = 10000, .strength_bonus = 3,
    .desc = "Power armor in black and red, maintained by people who understand it.",
  },
  [I_ROBES] = {
    .id = "robes", .name = "plain robes", .type = IT_ARMOR,
    .ac = 0, .dt = 0, .dr = 5, .weight = 4, .value = 20,
    .desc = "Coarse cloth. Anonymous, which has its uses.",
  },

  /* ------------------------------------------------------------- ammunition */
  [I_AMMO10] = { .id = "ammo10mm", .name = "10mm rounds", .type = IT_AMMO, .value = 1 },
  [I_AMMO223] = { .id = "ammo223", .name = ".223 rounds", .type = IT_AMMO, .value = 2 },
  [I_AMMO762] = { .id = "ammo762", .name = "7.62mm rounds", .type = IT_AMMO, .value = 2 },
  [I_AMMO5] = { .id = "ammo5mm", .name = "5mm rounds", .type = IT_AMMO, .value = 1 },
  [I_SHELLS] = { .id = "shells", .name = "shotgun shells", .type = IT_AMMO, .value = 2 },
  [I_CELLS] = { .id = "cells", .name = "microfusion cells", .type = IT_AMMO, .value = 5 },
  [I_ROCKETS] = { .id = "rockets", .name = "rockets", .type = IT_AMMO, .value = 25 },
  [I_FUEL] = { .id = "flamerFuel", .name = "flamer fuel", .type = IT_AMMO, .value = 3 },

  /* ------------------------------------------------------------- consumables */
  [I_STIMPAK] = {
    .id = "stimpak", .name = "stimpak", .type = IT_MISC, .value = 100, .heal = 15,
    .desc = "A syringe of healing chemicals. The needle is the worst part.",
  },
  [I_SUPERSTIM] = {
    .id = "superStimpak", .name = "super stimpak", .type = IT_MISC, .value = 250, .heal = 30,
    .desc = "Twice the dose, twice the sting.",
  },
  [I_RADAWAY] = {
    .id = "radaway", .name = "RadAway", .type = IT_MISC, .value = 200, .rads = 25,
    .desc = "An IV bag that chelates radiation out of your blood. Unpleasant, effective.",
  },
  [I_ANTIDOTE] = {
    .id = "antidote", .name = "antidote", .type = IT_MISC, .value = 75,
    .desc = "Neutralizes most venoms. Tastes like rust and mint.",
  },

  /* ------------------------------------------------------------- quest items */
  [I_WATERCHIP] = {
    .id = "waterChip", .name = "water chip", .type = IT_QUEST, .weight = 1,
    .desc = "A palm-sized water purification controller. Vault 13 dies without it.",
  },
  [I_LEDGER] = {
    .id = "ledger", .name = "Gizmo's ledger", .type = IT_QUEST, .weight = 1,
    .desc = "Numbers, names, and a lot of evidence that Gizmo is not a legitimate businessman.",
  },
  [I_NECKLACE] = {
    .id = "necklace", .name = "silver necklace", .type = IT_QUEST, .weight = 0, .value = 300,
    .desc = "A delicate silver chain with a locket. Worth more to its owner than to a fence.",
  },
  [I_HOLO_FEV] = {
    .id = "holodiskFEV", .name = "FEV research holodisk", .type = IT_QUEST,
    .desc = "Mariposa research logs. The Master was not always what he is now.",
  },
  [I_HOLO_MASTER] = {
    .id = "holodiskMaster", .name = "Cathedral holodisk", .type = IT_QUEST,
    .desc = "Cult records describing the Master as a savior. Some of it is even true.",
  },
  [I_V15KEY] = {
    .id = "vault15Key", .name = "Vault 15 keycard", .type = IT_QUEST,
    .desc = "A pre-war keycard for a vault that no longer has anything worth locking up.",
  },

  /* ------------------------------------------------------------- trade goods */
  [I_JUNK] = {
    .id = "junk", .name = "scrap junk", .type = IT_MISC, .weight = 2, .value = 15,
    .desc = "Bent metal, wire, and a circuit board with nothing left to say.",
  },
  [I_GEIGER] = {
    .id = "geigerCounter", .name = "Geiger counter", .type = IT_MISC, .weight = 2, .value = 120,
    .desc = "Clicks softly. Reassuring until it does not.",
  },
  [I_ROPE] = {
    .id = "rope", .name = "coil of rope", .type = IT_MISC, .weight = 3, .value = 25,
    .desc = "Forty feet of braided polymer. Useful in ways a gun is not.",
  },

  /* ------------------------------------------------------------- chems */
  [I_JET] = {
    .id = "jet", .name = "Jet", .type = IT_MISC, .value = 50,
    .chem = CHEM_JET, .addiction = 40,
    .desc = "A brahmin inhaler. Two hits of energy now, and a debt your body collects later.",
  },
  [I_PSYCHO] = {
    .id = "psycho", .name = "Psycho", .type = IT_MISC, .value = 100,
    .chem = CHEM_PSYCHO, .addiction = 20,
    .desc = "A combat stim. It makes you harder to hurt and meaner when you hit back.",
  },
  [I_BUFFOUT] = {
    .id = "buffout", .name = "Buffout", .type = IT_MISC, .value = 80,
    .chem = CHEM_BUFFOUT, .addiction = 25,
    .desc = "Pre-war strength pills. Your muscles get the news before your joints do.",
  },
  [I_MENTATS] = {
    .id = "mentats", .name = "Mentats", .type = IT_MISC, .value = 100,
    .chem = CHEM_MENTATS, .addiction = 20,
    .desc = "Little orange tablets. Everything gets quiet and very clear.",
  },
  [I_RADX] = {
    .id = "radx", .name = "Rad-X", .type = IT_MISC, .value = 75,
    .chem = CHEM_RADX, .addiction = 0,
    .desc = "A rad-blocking pill. It will not make the Glow safe, only survivable.",
  },

  /* ------------------------------------------------------------- quest items (expanded side quests) */
  [I_MEDCRATE] = {
    .id = "medCrate", .name = "medical crate", .type = IT_QUEST, .weight = 5,
    .desc = "Killian's missing shipment: bandages, antiseptic, and a dozen stimpaks.",
  },
  [I_SAMPLE] = {
    .id = "waterSample", .name = "water sample", .type = IT_QUEST,
    .desc = "A sealed vial of Necropolis water. Martha wants to know what is in it.",
  },
  [I_GUNPARTS] = {
    .id = "gunParts", .name = "crate of gun parts", .type = IT_QUEST, .weight = 3,
    .desc = "Oiled receivers, barrels and springs from a caravan that never arrived.",
  },
  [I_SCOUTTAGS] = {
    .id = "scoutTags", .name = "Blades scout tags", .type = IT_QUEST,
    .desc = "Two stamped steel tags on a chain. Razor will want to know where you found them.",
  },
  [I_PROTORECEIVER] = {
    .id = "prototypeReceiver", .name = "prototype receiver", .type = IT_QUEST, .weight = 2,
    .desc = "A hand-wound laser emitter, still in its shipping foam. Worth more to Rook than to anyone else.",
  },
  [I_PROTORIFLE] = {
    .id = "prototypeRifle", .name = "Gun Runners' prototype", .type = IT_WEAPON,
    .skill = SK_ENERGY, .dmg_min = 14, .dmg_max = 26, .ap = 4, .aimed_ap = 5,
    .range = 32, .ammo = I_CELLS, .mag = 20, .weight = 10, .value = 2600,
    .two_handed = 1, .min_strength = 5, .pierce = 4,
    .desc = "A pre-war laser rifle rebuilt around a hand-wound emitter. Lighter than it looks.",
  },
  [I_PATROLTAGS] = {
    .id = "patrolTags", .name = "Brotherhood holotags", .type = IT_QUEST,
    .desc = "Steel holotags stamped with a patrol number. Somebody in the bunker will know the names.",
  },
  [I_GLOWDISK] = {
    .id = "glowReadout", .name = "Glow technical readout", .type = IT_QUEST, .weight = 1,
    .desc = "A sealed pre-war plasma program, annotated by somebody who did not finish the thought. Proof you went down into the Glow.",
  },
};

int item_by_id(const char *id) {
  if (!id) return I_NONE;
  for (int i = 0; i < ITEM_COUNT; i++)
    if (strcmp(ITEMS[i].id, id) == 0) return i;
  return I_NONE;
}

const char *item_name(int id) {
  if (id < 0 || id >= ITEM_COUNT) return "?";
  return ITEMS[id].name;
}

int item_is_weapon(int id) { return id >= 0 && id < ITEM_COUNT && ITEMS[id].type == IT_WEAPON; }
int item_is_armor(int id) { return id >= 0 && id < ITEM_COUNT && ITEMS[id].type == IT_ARMOR; }
int item_is_ammo(int id) { return id >= 0 && id < ITEM_COUNT && ITEMS[id].type == IT_AMMO; }
int item_is_stackable(int id) {
  if (id < 0 || id >= ITEM_COUNT) return 0;
  return ITEMS[id].type == IT_AMMO || ITEMS[id].type == IT_MISC || ITEMS[id].type == IT_QUEST;
}
