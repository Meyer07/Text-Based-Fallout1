#ifndef CONTENT_H
#define CONTENT_H

#include "game.h"
#include "dice.h"
#include "enemies.h"
#include "shops.h"

#include <stddef.h>

#define COUNT(a) ((int)(sizeof (a) / sizeof (a)[0]))

extern const Location loc_vault13;
extern const Location loc_shady;
extern const Location loc_vault15;
extern const Location loc_junktown;
extern const Location loc_hub;
extern const Location loc_necropolis;
extern const Location loc_bos;
extern const Location loc_boneyard;
extern const Location loc_mariposa;
extern const Location loc_cathedral;
extern const Location loc_glow;

/* The Glow gets hotter with every visit. */
int glow_descent_rads(const Game *g);

#endif
