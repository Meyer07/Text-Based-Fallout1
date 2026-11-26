#include "enemies.h"

const EnemyDef E_RAT = {
  .id = "rat", .name = "giant rat", .hp = 8, .ac = 2, .dt = 0, .dr = 0,
  .skill = 40, .weapon = I_NONE, .dmg_min = 1, .dmg_max = 3, .xp = 25,
  .loot_item = I_NONE, .sequence = 4,
};

const EnemyDef E_RADSCORPION = {
  .id = "radscorpion", .name = "radscorpion", .hp = 22, .ac = 8, .dt = 1, .dr = 5,
  .skill = 55, .weapon = I_NONE, .dmg_min = 6, .dmg_max = 12, .xp = 60,
  .loot_item = I_NONE, .sequence = 10, .poison = 2,
};

const EnemyDef E_RAIDER = {
  .id = "raider", .name = "raider", .hp = 20, .ac = 6, .dt = 1, .dr = 10,
  .skill = 50, .weapon = I_PISTOL10, .dmg_min = 5, .dmg_max = 12, .xp = 50,
  .caps_min = 10, .caps_max = 40, .loot_item = I_AMMO10, .loot_chance = 40,
  .sequence = 8,
};

const EnemyDef E_KHAN = {
  .id = "khan", .name = "Khan raider", .hp = 25, .ac = 7, .dt = 2, .dr = 15,
  .skill = 55, .weapon = I_SMG, .dmg_min = 5, .dmg_max = 12, .xp = 70,
  .caps_min = 20, .caps_max = 60, .loot_item = I_STIMPAK, .loot_chance = 30,
  .sequence = 9,
};

const EnemyDef E_THUG = {
  .id = "thug", .name = "thug", .hp = 18, .ac = 4, .dt = 0, .dr = 0,
  .skill = 50, .weapon = I_KNUCKLES, .dmg_min = 3, .dmg_max = 9, .xp = 35,
  .caps_min = 5, .caps_max = 20, .loot_item = I_NONE, .sequence = 7,
};

const EnemyDef E_GANGSTER = {
  .id = "gangster", .name = "Gizmo's man", .hp = 22, .ac = 6, .dt = 2, .dr = 10,
  .skill = 55, .weapon = I_PISTOL10, .dmg_min = 5, .dmg_max = 12, .xp = 55,
  .caps_min = 20, .caps_max = 50, .loot_item = I_AMMO10, .loot_chance = 50,
  .sequence = 8,
};

const EnemyDef E_DOG = {
  .id = "dog", .name = "wild dog", .hp = 15, .ac = 5, .dt = 0, .dr = 0,
  .skill = 55, .weapon = I_NONE, .dmg_min = 3, .dmg_max = 9, .xp = 30,
  .loot_item = I_NONE, .sequence = 11,
};

const EnemyDef E_GHOUL = {
  .id = "ghoul", .name = "ghoul", .hp = 18, .ac = 5, .dt = 1, .dr = 5,
  .skill = 50, .weapon = I_KNIFE, .dmg_min = 1, .dmg_max = 6, .xp = 40,
  .loot_item = I_NONE, .sequence = 6,
};

const EnemyDef E_REGULATOR = {
  .id = "regulator", .name = "Regulator", .hp = 30, .ac = 8, .dt = 3, .dr = 20,
  .skill = 60, .weapon = I_PISTOL10, .dmg_min = 5, .dmg_max = 12, .xp = 80,
  .caps_min = 20, .caps_max = 60, .loot_item = I_AMMO10, .loot_chance = 50,
  .sequence = 9,
};

const EnemyDef E_BLADE = {
  .id = "blade", .name = "Blade", .hp = 28, .ac = 7, .dt = 2, .dr = 15,
  .skill = 60, .weapon = I_KNIFE, .dmg_min = 1, .dmg_max = 6, .xp = 70,
  .caps_min = 10, .caps_max = 40, .loot_item = I_NONE, .sequence = 9,
};

const EnemyDef E_CULTIST = {
  .id = "cultist", .name = "Cathedral cultist", .hp = 20, .ac = 5, .dt = 1, .dr = 10,
  .skill = 50, .weapon = I_PISTOL10, .dmg_min = 5, .dmg_max = 12, .xp = 60,
  .caps_min = 10, .caps_max = 40, .loot_item = I_AMMO10, .loot_chance = 40,
  .sequence = 8,
};

const EnemyDef E_MUTANT = {
  .id = "mutant", .name = "super mutant", .hp = 60, .ac = 10, .dt = 5, .dr = 25,
  .skill = 65, .weapon = I_ASSAULT, .dmg_min = 8, .dmg_max = 16, .xp = 200,
  .caps_min = 40, .caps_max = 100, .loot_item = I_CELLS, .loot_chance = 25,
  .sequence = 9,
};

const EnemyDef E_NIGHTKIN = {
  .id = "nightkin", .name = "nightkin", .hp = 70, .ac = 12, .dt = 6, .dr = 30,
  .skill = 70, .weapon = I_SLEDGE, .dmg_min = 4, .dmg_max = 12, .xp = 250,
  .caps_min = 20, .caps_max = 80, .loot_item = I_STIMPAK, .loot_chance = 30,
  .sequence = 10,
};

const EnemyDef E_DEATHCLAW = {
  .id = "deathclaw", .name = "deathclaw", .hp = 80, .ac = 12, .dt = 6, .dr = 20,
  .skill = 75, .weapon = I_NONE, .dmg_min = 12, .dmg_max = 30, .xp = 300,
  .loot_item = I_NONE, .sequence = 14,
};

const EnemyDef E_KNIGHT = {
  .id = "knight", .name = "Brotherhood knight", .hp = 45, .ac = 15, .dt = 6, .dr = 35,
  .skill = 65, .weapon = I_LASERRIFLE, .dmg_min = 15, .dmg_max = 30, .xp = 120,
  .loot_item = I_CELLS, .loot_chance = 30, .sequence = 10,
};

const EnemyDef E_INITIATE = {
  .id = "initiate", .name = "Brotherhood initiate", .hp = 30, .ac = 8, .dt = 2, .dr = 15,
  .skill = 55, .weapon = I_SLEDGE, .dmg_min = 4, .dmg_max = 12, .xp = 120,
  .loot_item = I_NONE, .sequence = 8,
};

const EnemyDef E_GIZMO = {
  .id = "gizmo", .name = "Gizmo", .hp = 50, .ac = 8, .dt = 3, .dr = 25,
  .skill = 60, .weapon = I_PISTOL223, .dmg_min = 15, .dmg_max = 25, .xp = 150,
  .caps_min = 100, .caps_max = 200, .loot_item = I_PISTOL223, .loot_chance = 100,
  .sequence = 9,
};

const EnemyDef E_KILLIAN = {
  .id = "killian", .name = "Killian Darkwater", .hp = 45, .ac = 10, .dt = 4, .dr = 30,
  .skill = 65, .weapon = I_SHOTGUN, .dmg_min = 15, .dmg_max = 25, .xp = 120,
  .caps_min = 50, .caps_max = 100, .loot_item = I_SHOTGUN, .loot_chance = 100,
  .sequence = 10,
};

const EnemyDef E_SET = {
  .id = "set", .name = "Set", .hp = 60, .ac = 8, .dt = 3, .dr = 20,
  .skill = 60, .weapon = I_RIPPER, .dmg_min = 12, .dmg_max = 22, .xp = 150,
  .caps_min = 50, .caps_max = 100, .loot_item = I_NONE, .sequence = 8,
};

const EnemyDef E_MASTER = {
  .id = "master", .name = "The Master", .hp = 250, .ac = 18, .dt = 10, .dr = 50,
  .skill = 80, .weapon = I_LASERPISTOL, .dmg_min = 10, .dmg_max = 20, .xp = 1000,
  .loot_item = I_HOLO_MASTER, .loot_chance = 100, .sequence = 12,
};

const EnemyDef E_LIEUTENANT = {
  .id = "lieutenant", .name = "mutant lieutenant", .hp = 100, .ac = 12, .dt = 6, .dr = 30,
  .skill = 70, .weapon = I_LASERRIFLE, .dmg_min = 15, .dmg_max = 30, .xp = 350,
  .caps_min = 50, .caps_max = 150, .loot_item = I_CELLS, .loot_chance = 60,
  .sequence = 11,
};

const EnemyDef E_DECKER = {
  .id = "decker", .name = "Decker", .hp = 55, .ac = 9, .dt = 3, .dr = 25,
  .skill = 62, .weapon = I_PISTOL223, .dmg_min = 15, .dmg_max = 25, .xp = 160,
  .caps_min = 100, .caps_max = 200, .loot_item = I_PISTOL223, .loot_chance = 100,
  .sequence = 10,
};

const EnemyDef E_DOC = {
  .id = "doc", .name = "Doc Morbid", .hp = 25, .ac = 5, .dt = 1, .dr = 10,
  .skill = 45, .weapon = I_KNIFE, .dmg_min = 1, .dmg_max = 6, .xp = 60,
  .loot_item = I_STIMPAK, .loot_chance = 100, .sequence = 6,
};
