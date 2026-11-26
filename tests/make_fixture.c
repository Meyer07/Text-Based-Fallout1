#include "game.h"

#include <stdio.h>
#include <stdlib.h>
#include <string.h>

int main(int argc, char **argv) {
  const char *loc_id = argc > 1 ? argv[1] : "boneyard";
  const char *area_id = argc > 2 ? argv[2] : "subway";
  int rep_ady = argc > 3 ? atoi(argv[3]) : 0;

  Game g;
  Special s;
  memset(&s, 0, sizeof s);
  s.strength = 8;
  s.perception = 8;
  s.endurance = 8;
  s.charisma = 5;
  s.intelligence = 8;
  s.agility = 10;
  s.luck = 6;

  int tags[3] = { SK_SMALL_GUNS, SK_ENERGY, SK_SPEECH };
  game_new(&g, "Tester", 0, s, NULL, 0, tags);
  g.p.level = 8;
  g.p.hp_bonus = 120;
  g.p.skills[SK_SMALL_GUNS] = 170;
  g.p.skills[SK_ENERGY] = 180;
  g.p.skills[SK_SPEECH] = 120;
  add_item(&g, I_LASERRIFLE, 1);
  add_item(&g, I_CELLS, 100);
  add_item(&g, I_STIMPAK, 5);
  add_item(&g, I_POWERARMOR, 1);
  g.p.weapon = I_LASERRIFLE;
  g.p.rounds[I_LASERRIFLE] = 25;
  g.p.armor = I_POWERARMOR;
  g.p.caps = 500;

  int loc = find_location(loc_id);
  if (loc < 0) {
    fprintf(stderr, "unknown location %s\n", loc_id);
    return 1;
  }
  g.loc = loc;
  int area = find_area(LOCATIONS[loc], area_id);
  if (area < 0) {
    fprintf(stderr, "unknown area %s\n", area_id);
    return 1;
  }
  g.area = area;
  g.discovered[loc] = 1;
  g.rep[REP_ADYTUM] = rep_ady;

  sync_player(&g);
  Derived d;
  derived_stats(&g.p, &d);
  g.p.hp = d.max_hp;
  if (!save_game(&g, 1)) {
    fprintf(stderr, "save failed\n");
    return 1;
  }
  return 0;
}
