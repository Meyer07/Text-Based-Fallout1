#ifndef ITEMS_H
#define ITEMS_H

#include "chems.h"
#include "skills.h"

typedef enum {
  I_NONE = -1,
  I_KNIFE, I_SPEAR, I_SLEDGE, I_RIPPER, I_POWERFIST, I_KNUCKLES,
  I_PISTOL10, I_PISTOL223, I_SMG, I_SHOTGUN, I_HUNTING, I_ASSAULT,
  I_MINIGUN, I_ROCKET, I_FLAMER,
  I_LASERPISTOL, I_LASERRIFLE, I_PLASMA,
  I_VAULTSUIT, I_LEATHERJACKET, I_LEATHERARMOR, I_METALARMOR,
  I_COMBATARMOR, I_POWERARMOR, I_BOSARMOR, I_ROBES,
  I_AMMO10, I_AMMO223, I_AMMO762, I_AMMO5, I_SHELLS, I_CELLS, I_ROCKETS, I_FUEL,
  I_STIMPAK, I_SUPERSTIM, I_RADAWAY, I_ANTIDOTE,
  I_WATERCHIP, I_LEDGER, I_NECKLACE, I_HOLO_FEV, I_HOLO_MASTER, I_V15KEY,
  I_JUNK, I_GEIGER, I_ROPE,
  I_JET, I_PSYCHO, I_BUFFOUT, I_MENTATS, I_RADX,
  I_MEDCRATE, I_SAMPLE, I_GUNPARTS,
  I_SCOUTTAGS, I_PROTORECEIVER, I_PROTORIFLE, I_PATROLTAGS, I_GLOWDISK,
  ITEM_COUNT
} ItemId;

typedef enum {
  IT_WEAPON, IT_ARMOR, IT_AMMO, IT_MISC, IT_QUEST
} ItemType;

typedef struct {
  const char *id;
  const char *name;
  const char *desc;
  int type;
  int skill;         /* SkillId for weapons */
  int dmg_min, dmg_max;
  int ap, aimed_ap, range;
  int burst;         /* rounds fired in a burst, 0 for single shot */
  int ammo, mag;     /* mag > 0 means the weapon needs ammunition */
  int pierce;        /* reduces target DT */
  int weight, value;
  int ac, dt, dr, strength_bonus;
  int heal, rads;
  int chem;          /* ChemId for usable drugs */
  int addiction;     /* percent chance to become addicted on use */
  int one_handed, two_handed, min_strength;
} ItemDef;

extern const ItemDef ITEMS[ITEM_COUNT];

int item_by_id(const char *id);
const char *item_name(int id);
int item_is_weapon(int id);
int item_is_armor(int id);
int item_is_ammo(int id);
int item_is_stackable(int id);

#endif
