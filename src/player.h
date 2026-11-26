#ifndef PLAYER_H
#define PLAYER_H

#include "items.h"
#include "perks.h"
#include "skills.h"
#include "traits.h"

#define MAX_INV 64
#define MAX_TRAITS 2
#define MAX_TAGS 3

typedef struct {
  int strength, perception, endurance, charisma, intelligence, agility, luck;
} Special;

typedef struct {
  int item;
  int qty;
} InvSlot;

typedef struct Player {
  char name[40];
  int sex;                 /* 0 male, 1 female */
  Special s;
  int traits[MAX_TRAITS];
  int ntraits;
  int tags[MAX_TAGS];
  int skills[SK_COUNT];
  int perks[PERK_COUNT];   /* ranks */
  int level;
  int xp;
  int hp;
  int hp_bonus;
  int skill_points;
  int rads;
  int chem;                /* active ChemId */
  long chem_until;         /* absolute game hour when it wears off */
  int chem_stat[7];        /* stat deltas currently applied by the active chem */
  int chem_ap;
  int chem_damage;
  int chem_dr;
  int chem_rad_resist;
  int addicted[CHEM_COUNT];
  int withdraw_active[CHEM_COUNT];
  int withdraw_stat[7];    /* stat deltas currently applied by withdrawal */
  int caps;
  InvSlot inv[MAX_INV];
  int ninv;
  int weapon;              /* ItemId or I_NONE */
  int armor;
  int rounds[ITEM_COUNT];  /* rounds loaded per weapon */
  int crippled;            /* bitmask: 1 left arm, 2 right arm, 4 left leg, 8 right leg */
  int kills;
} Player;

#define LIMB_LEFT_ARM 1
#define LIMB_RIGHT_ARM 2
#define LIMB_LEFT_LEG 4
#define LIMB_RIGHT_LEG 8

#endif
