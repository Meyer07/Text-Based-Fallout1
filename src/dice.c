#include "dice.h"

#include <stdlib.h>

int dice_roll(int sides) {
  if (sides <= 0) return 0;
  return 1 + rand() % sides;
}

int dice_range(int min, int max) {
  if (max <= min) return min;
  return min + rand() % (max - min + 1);
}

bool dice_chance(int percent) {
  if (percent <= 0) return false;
  if (percent >= 100) return true;
  return (rand() % 100) < percent;
}

int dice_pick(int count) {
  if (count <= 0) return 0;
  return rand() % count;
}

int dice_clampi(int value, int low, int high) {
  if (value < low) return low;
  if (value > high) return high;
  return value;
}
