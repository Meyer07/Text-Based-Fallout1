#ifndef DICE_H
#define DICE_H

#include <stdbool.h>

int dice_roll(int sides);
int dice_range(int min, int max);
bool dice_chance(int percent);
int dice_pick(int count);
int dice_clampi(int value, int low, int high);

#endif
