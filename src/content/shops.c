#include "shops.h"
#include "content.h"

Shop SHOP_KILLIAN = {
  .name = "Killian's General Store",
  .faction = REP_JUNKTOWN,
  .caps = 400,
  .stock = {
    { I_AMMO10, 60 }, { I_SHELLS, 24 }, { I_STIMPAK, 4 },
    { I_PISTOL10, 1 }, { I_LEATHERJACKET, 1 }, { I_KNIFE, 2 },
    { I_JET, 2 }, { I_BUFFOUT, 1 }, { I_MENTATS, 1 },
  },
  .nstock = 9,
  .greeting = "Killian keeps the shelves tidy and the shotgun under the counter. "
              "\"Buying or selling, friend?\"",
};

Shop SHOP_DOC = {
  .name = "Doc Morbid's",
  .faction = REP_JUNKTOWN,
  .caps = 200,
  .stock = {
    { I_STIMPAK, 5 }, { I_RADAWAY, 2 }, { I_ANTIDOTE, 2 },
    { I_JET, 3 }, { I_PSYCHO, 2 }, { I_BUFFOUT, 2 }, { I_MENTATS, 2 }, { I_RADX, 2 },
  },
  .nstock = 8,
  .greeting = "The doctor's apron is clean. The back room smells like a butcher's. "
              "\"Medical supplies. Nothing else.\"",
};

Shop SHOP_JAKE = {
  .name = "Jake's Gun Shop",
  .faction = REP_HUB,
  .caps = 600,
  .stock = {
    { I_HUNTING, 1 }, { I_PISTOL223, 1 }, { I_AMMO223, 40 },
    { I_SHOTGUN, 1 }, { I_SHELLS, 30 }, { I_LEATHERARMOR, 1 }, { I_METALARMOR, 1 },
    { I_BUFFOUT, 2 }, { I_PSYCHO, 1 },
  },
  .nstock = 9,
  .greeting = "Jake is missing two fingers and does not explain why. The guns behind him "
              "are very well oiled.",
};

Shop SHOP_GUNRUNNERS = {
  .name = "Gun Runners",
  .faction = REP_GUNRUNNERS,
  .caps = 1500,
  .stock = {
    { I_ASSAULT, 1 }, { I_AMMO762, 90 }, { I_COMBATARMOR, 1 },
    { I_LASERPISTOL, 1 }, { I_CELLS, 40 }, { I_MINIGUN, 1 }, { I_AMMO5, 120 },
    { I_PSYCHO, 2 },
  },
  .nstock = 8,
  .greeting = "The Gun Runners do not haggle. They do, however, take caps.",
};

Shop SHOP_BOS = {
  .name = "Brotherhood Armory",
  .faction = REP_BOS,
  .caps = 1000,
  .stock = {
    { I_LASERRIFLE, 1 }, { I_CELLS, 80 }, { I_PLASMA, 1 },
    { I_COMBATARMOR, 1 }, { I_STIMPAK, 5 }, { I_RADX, 2 }, { I_MENTATS, 2 },
  },
  .nstock = 7,
  .greeting = "A scribe in a clean robe watches you touch nothing. \"Requisition forms, "
              "or caps. The Brotherhood prefers forms.\"",
};

Shop SHOP_TRADER = {
  .name = "Wandering Trader",
  .faction = -1,
  .caps = 300,
  .stock = {
    { I_STIMPAK, 2 }, { I_AMMO10, 30 }, { I_SHELLS, 10 },
    { I_JUNK, 2 }, { I_ROPE, 1 }, { I_LEATHERARMOR, 1 },
    { I_JET, 1 }, { I_MENTATS, 1 },
  },
  .nstock = 8,
  .greeting = "A brahmin-drawn cart, a tired man with a rifle across his knees, and the "
              "smell of old leather. \"Road's been bad. Buy something.\"",
};

/* The shops above are live state: buying and selling rewrite them in place. Keep
   a copy of how they opened so a restock can put the shelves back. */
static Shop *const ALL_SHOPS[] = {
  &SHOP_KILLIAN, &SHOP_DOC, &SHOP_JAKE, &SHOP_GUNRUNNERS, &SHOP_BOS, &SHOP_TRADER,
};
static Shop shelves_at_open[COUNT(ALL_SHOPS)];
static int shelves_captured;

void shops_init(void) {
  for (int i = 0; i < COUNT(ALL_SHOPS); i++) shelves_at_open[i] = *ALL_SHOPS[i];
  shelves_captured = 1;
}

void shops_restock(void) {
  if (!shelves_captured) shops_init();
  for (int i = 0; i < COUNT(ALL_SHOPS); i++) *ALL_SHOPS[i] = shelves_at_open[i];
}
