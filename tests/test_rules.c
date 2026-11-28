#include "game.h"
#include "perks.h"
#include "rules.h"
#include "items.h"
#include "art.h"
#include "content/content.h"
#include "content/shops.h"

#include <string.h>

#include <assert.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>

static Special make_special(int value) {
  Special s;
  s.strength = value;
  s.perception = value;
  s.endurance = value;
  s.charisma = value;
  s.intelligence = value;
  s.agility = value;
  s.luck = value;
  return s;
}

static Player make_player(void) {
  Player p;
  memset(&p, 0, sizeof p);
  p.s = make_special(5);
  p.level = 1;
  p.weapon = I_NONE;
  p.armor = I_NONE;
  return p;
}

static void test_base_skills(void) {
  Special s = make_special(5);
  assert(base_skill(SK_SMALL_GUNS, &s) == 25);
  assert(base_skill(SK_UNARMED, &s) == 50);
  assert(base_skill(SK_MELEE, &s) == 40);
  assert(base_skill(SK_SPEECH, &s) == 25);
  assert(base_skill(SK_SCIENCE, &s) == 20);
  assert(base_skill(SK_OUTDOORSMAN, &s) == 20);
}

static void test_derived(void) {
  Player p = make_player();
  Derived d;
  derived_stats(&p, &d);
  assert(d.max_hp == 30);
  assert(d.ap == 7);
  assert(d.ac == 5);
  assert(d.carry == 150);
  assert(d.melee_damage == 0);
  assert(d.sequence == 10);
  assert(d.healing_rate == 1);
  assert(d.crit_chance == 5);
  assert(d.skill_points == 15);
  assert(d.rad_resist == 10);
  assert(d.poison_resist == 25);

  p.traits[0] = TR_SMALL_FRAME;
  p.ntraits = 1;
  derived_stats(&p, &d);
  assert(d.carry == 100);
  assert(d.ac == 5);
}

static void test_xp_curve(void) {
  assert(xp_for_level(1) == 0);
  assert(xp_for_level(2) == 1000);
  assert(xp_for_level(3) == 3000);
  assert(xp_for_level(4) == 6000);
  assert(level_from_xp(0) == 1);
  assert(level_from_xp(999) == 1);
  assert(level_from_xp(1000) == 2);
  assert(level_from_xp(2999) == 2);
  assert(level_from_xp(3000) == 3);
  assert(level_from_xp(6000) == 4);
  assert(hp_gain_per_level(5) == 4);
}

static void test_perks(void) {
  Player p = make_player();
  p.skills[SK_BARTER] = 20;
  assert(skill_value(&p, SK_BARTER) == 20);
  p.perks[P_SALESMAN] = 1;
  assert(skill_value(&p, SK_BARTER) == 30);
  p.perks[P_MEDIC] = 1;
  assert(skill_value(&p, SK_FIRSTAID) == 10);

  p.perks[P_ACTION_BOY] = 1;
  Derived d;
  derived_stats(&p, &d);
  assert(d.ap == 8);

  Player q = make_player();
  q.s.agility = 6;
  q.level = 3;
  assert(perk_available(&q, P_ACTION_BOY) == 1);
  q.level = 2;
  assert(perk_available(&q, P_BONUS_ROF) == 0);
  q.level = 6;
  assert(perk_available(&q, P_BONUS_ROF) == 1);
}

static void test_inventory(void) {
  Game g;
  memset(&g, 0, sizeof g);
  g.p.weapon = I_NONE;
  g.p.armor = I_NONE;

  assert(add_item(&g, I_STIMPAK, 3) == 1);
  assert(count_item(&g, I_STIMPAK) == 3);
  assert(g.p.ninv == 1);
  assert(add_item(&g, I_STIMPAK, 2) == 1);
  assert(count_item(&g, I_STIMPAK) == 5);
  assert(g.p.ninv == 1);
  assert(remove_item(&g, I_STIMPAK, 4) == 1);
  assert(count_item(&g, I_STIMPAK) == 1);
  assert(remove_item(&g, I_STIMPAK, 1) == 1);
  assert(g.p.ninv == 0);
  assert(!has_item(&g, I_STIMPAK));

  assert(add_item(&g, I_PISTOL10, 1) == 1);
  assert(add_item(&g, I_PISTOL10, 1) == 1);
  assert(g.p.ninv == 2);
}

static void test_carry_weight(void) {
  Player p = make_player();
  p.inv[0].item = I_SLEDGE;
  p.inv[0].qty = 1;
  p.inv[1].item = I_AMMO10;
  p.inv[1].qty = 100;
  p.ninv = 2;
  assert(carried_weight(&p) == 12);
}

static void test_chems(void) {
  Game g;
  memset(&g, 0, sizeof g);
  g.p = make_player();
  g.p.weapon = I_NONE;
  g.p.armor = I_NONE;
  g.day = 1;
  g.hour = 8;

  assert(ITEMS[I_JET].chem == CHEM_JET);
  assert(ITEMS[I_RADX].addiction == 0);

  chem_use(&g, CHEM_BUFFOUT, 0);
  Derived d;
  derived_stats(&g.p, &d);
  assert(g.p.chem == CHEM_BUFFOUT);
  assert(g.p.s.strength == 7);
  assert(g.p.s.endurance == 6);
  assert(g.p.chem_until == 38);
  assert(d.max_hp == 34);

  g.hour = 14;
  chem_update(&g);
  assert(g.p.chem == CHEM_NONE);
  assert(g.p.s.strength == 5);
  assert(g.p.s.endurance == 5);

  g.p.addicted[CHEM_BUFFOUT] = 1;
  chem_use(&g, CHEM_BUFFOUT, 0);
  g.hour += 7;
  chem_update(&g);
  assert(g.p.s.strength == 4);
  assert(g.p.withdraw_active[CHEM_BUFFOUT]);
  chem_cure_all(&g);
  assert(g.p.s.strength == 5);
  assert(chem_addicted_count(&g) == 0);

  chem_use(&g, CHEM_JET, 0);
  derived_stats(&g.p, &d);
  assert(d.ap == 9);
  assert(g.p.chem_ap == 2);
  g.day = 2;
  g.hour = 1;
  chem_update(&g);
  derived_stats(&g.p, &d);
  assert(g.p.chem == CHEM_NONE);
  assert(d.ap == 7);

  g.p.rads = 0;
  g.p.chem_rad_resist = 25;
  chem_apply_rads(&g, 20);
  assert(g.p.rads > 0 && g.p.rads < 20);
}

static void test_reputation(void) {
  Game g;
  memset(&g, 0, sizeof g);

  assert(REP_COUNT == 7);
  assert(rep_value(&g, REP_JUNKTOWN) == 0);
  assert(strcmp(rep_label(0), "Neutral") == 0);
  assert(strcmp(rep_label(10), "Accepted") == 0);
  assert(strcmp(rep_label(40), "Liked") == 0);
  assert(strcmp(rep_label(75), "Idolized") == 0);
  assert(strcmp(rep_label(-10), "Shunned") == 0);
  assert(strcmp(rep_label(-40), "Hated") == 0);
  assert(strcmp(rep_label(-75), "Vilified") == 0);

  rep_add(&g, REP_JUNKTOWN, 50);
  assert(rep_value(&g, REP_JUNKTOWN) == 50);
  rep_add(&g, REP_JUNKTOWN, 200);
  assert(rep_value(&g, REP_JUNKTOWN) == 100);
  rep_add(&g, REP_JUNKTOWN, -500);
  assert(rep_value(&g, REP_JUNKTOWN) == -100);
  assert(rep_value(&g, REP_COUNT) == 0);

  assert(strcmp(karma_title(0), "Wanderer") == 0);
  assert(strcmp(karma_title(80), "Saint") == 0);
  assert(strcmp(karma_title(-80), "Butcher") == 0);
  karma_add(&g, 30);
  assert(g.karma == 30);
  karma_add(&g, 500);
  assert(g.karma == 100);
  karma_add(&g, -1000);
  assert(g.karma == -100);

  char epitaph[512];
  reputation_epitaph(&g, epitaph, sizeof epitaph);
  assert(epitaph[0] != '\0');
}

static void test_later_area_content(void) {
  assert(Q_scout < QUEST_COUNT && Q_guns < QUEST_COUNT);
  assert(Q_patrol < QUEST_COUNT && Q_follower < QUEST_COUNT);
  assert(F_scout_quest < FLAG_COUNT && F_prototype_taken < FLAG_COUNT);
  assert(F_patrol_found < FLAG_COUNT && F_jules_found < FLAG_COUNT);
  assert(F_range_cleared < FLAG_COUNT);

  const Location *boneyard = LOCATIONS[find_location("boneyard")];
  assert(find_area(boneyard, "subway") >= 0);
  assert(find_area(boneyard, "range") >= 0);
  const Location *bos = LOCATIONS[find_location("bos")];
  assert(find_area(bos, "workshop") >= 0);
  const Location *mariposa = LOCATIONS[find_location("mariposa")];
  assert(find_area(mariposa, "cells") >= 0);
  const Location *cathedral = LOCATIONS[find_location("cathedral")];
  assert(find_area(cathedral, "dormitory") >= 0);

  assert(ITEMS[I_PROTORIFLE].type == IT_WEAPON);
  assert(ITEMS[I_SCOUTTAGS].type == IT_QUEST);
}

static void test_art_and_gates(void) {
  Game g;
  memset(&g, 0, sizeof g);
  g.rep[REP_JUNKTOWN] = 45;
  g.rep[REP_BOS] = -5;
  assert(rep_at_least(&g, REP_JUNKTOWN, 40));
  assert(!rep_at_least(&g, REP_JUNKTOWN, 75));
  assert(!rep_at_least(&g, REP_BOS, 40));

  assert(F_favor_killian < FLAG_COUNT && F_favor_razor < FLAG_COUNT);
  assert(F_favor_rook < FLAG_COUNT && F_favor_vree < FLAG_COUNT);
  assert(F_favor_nicole < FLAG_COUNT);

  for (int i = 0; i < NLOCATIONS_TOTAL; i++) {
    const Location *loc = LOCATIONS[i];
    assert(art_has_area(loc->id, loc->entry));
  }
  assert(art_has_area("boneyard", "subway"));
  assert(art_has_area("boneyard", "range"));
  assert(art_has_area("bos", "workshop"));
  assert(art_has_area("mariposa", "cells"));
  assert(art_has_area("cathedral", "dormitory"));
  assert(!art_has_area("vault13", "nowhere"));

  assert(art_has_portrait("overseer"));
  assert(art_has_portrait("killian"));
  assert(art_has_portrait("master"));
  assert(art_has_portrait("vree"));
  assert(!art_has_portrait("not_an_npc"));
}

static void test_saves_and_death(void) {
  char origin[512];
  assert(getcwd(origin, sizeof origin) != NULL);
  char dir[] = "/tmp/txtfallout-restart-XXXXXX";
  assert(mkdtemp(dir) != NULL);
  assert(chdir(dir) == 0);

  int tags[MAX_TAGS];
  for (int i = 0; i < MAX_TAGS; i++) tags[i] = -1;

  Game g;
  memset(&g, 0, sizeof g);
  game_new(&g, "Restarter", 0, make_special(5), NULL, 0, tags);
  assert(g.last_slot == 0);
  assert(g.difficulty == DIFF_NORMAL);
  assert(!restart_from_save(&g)); /* nothing saved yet */
  assert(g.p.hp == 30);

  assert(difficulty_edge(DIFF_EASY) > difficulty_edge(DIFF_NORMAL));
  assert(difficulty_edge(DIFF_NORMAL) > difficulty_edge(DIFF_HARD));
  assert(difficulty_edge(-1) == difficulty_edge(DIFF_NORMAL));
  assert(difficulty_edge(DIFF_COUNT) == difficulty_edge(DIFF_NORMAL));

  g.difficulty = DIFF_HARD;
  g.glow_trips = 3;
  g.p.caps = 42;
  set_flag(&g, F_chip_returned, 1);
  assert(save_game(&g, 2));
  g.last_slot = 2; /* what the save command records */

  char summary[160];
  assert(save_summary(2, summary, sizeof summary));
  assert(strstr(summary, "Restarter") != NULL);
  assert(strstr(summary, "level 1") != NULL);
  assert(strstr(summary, "Vault 13") != NULL);
  assert(!save_summary(3, summary, sizeof summary));

  char who[40];
  assert(slot_dweller(2, who, sizeof who));
  assert(strcmp(who, "Restarter") == 0);
  assert(!slot_dweller(3, who, sizeof who)); /* empty slot, no dweller */

  g.p.hp = 0;
  g.p.caps = 0;
  set_flag(&g, F_chip_returned, 0);
  g.game_over = OVER_DEATH;

  assert(restart_from_save(&g));
  assert(g.game_over == OVER_NONE);
  assert(!g.finished);
  assert(!g.in_combat);
  assert(g.mode == MODE_AREA);
  assert(g.p.hp == 30);
  assert(g.p.caps == 42);
  assert(g.difficulty == DIFF_HARD);
  assert(g.glow_trips == 3);
  assert(player_flag(&g, F_chip_returned));
  assert(g.last_slot == 2); /* load_game records the slot it read */

  g.game_over = OVER_DEATH;
  g.last_slot = 0;
  assert(!restart_from_save(&g));
  assert(g.game_over == OVER_DEATH);

  g.last_slot = 3; /* empty slot */
  assert(!restart_from_save(&g));
  assert(g.game_over == OVER_DEATH);

  remove(save_path(2));
  assert(chdir(origin) == 0);
  rmdir(dir);
}

static void test_mariposa_ruin(void) {
  Game g;
  memset(&g, 0, sizeof g);
  const Location *loc = LOCATIONS[find_location("mariposa")];
  const Area *surface = &loc->areas[find_area(loc, "surface")];
  assert(surface->dyn_desc != NULL);

  int entry = -1;
  for (int i = 0; i < surface->nactions; i++)
    if (surface->actions[i].avail && strcmp(surface->actions[i].label, "Approach the base") == 0)
      entry = i;
  assert(entry >= 0);
  assert(surface->actions[entry].avail(&g));
  const char *intact = surface->dyn_desc(&g);

  set_flag(&g, F_mariposa_destroyed, 1);
  assert(!surface->actions[entry].avail(&g)); /* the entrance is sealed */
  assert(strcmp(intact, surface->dyn_desc(&g)) != 0);
}

static void test_shop_restock(void) {
  shops_init();
  int slot = -1;
  for (int i = 0; i < SHOP_JAKE.nstock; i++)
    if (SHOP_JAKE.stock[i].item == I_AMMO223) slot = i;
  assert(slot >= 0);
  int stocked = SHOP_JAKE.stock[slot].qty;
  int rows = SHOP_JAKE.nstock;

  Game g;
  memset(&g, 0, sizeof g);
  g.water_days = 100;
  g.day = SHOP_RESTOCK_DAYS - 1;

  SHOP_JAKE.stock[slot].qty = 0;
  SHOP_JAKE.nstock = 12; /* shelves filled up with loot */
  advance_days(&g, 1);
  assert(g.day == SHOP_RESTOCK_DAYS);
  assert(SHOP_JAKE.stock[slot].qty == stocked);
  assert(SHOP_JAKE.nstock == rows);

  SHOP_JAKE.stock[slot].qty = 0;
  advance_days(&g, 1); /* midweek, nothing restocks */
  assert(SHOP_JAKE.stock[slot].qty == 0);

  shops_restock();
  assert(SHOP_JAKE.stock[slot].qty == stocked);
}

static void test_glow_trial(void) {
  int index = find_location("glow");
  assert(index >= 0);
  const Location *loc = LOCATIONS[index];
  assert(find_area(loc, "rim") >= 0);
  assert(find_area(loc, "annex") >= 0);
  assert(art_has_area("glow", "rim"));
  assert(Q_glow < QUEST_COUNT && F_glow_quest < FLAG_COUNT && F_glow_disk_taken < FLAG_COUNT);
  assert(strcmp(quest_name(Q_glow), "The Glow") == 0);
  assert(ITEMS[I_GLOWDISK].type == IT_QUEST);

  Game g;
  memset(&g, 0, sizeof g);
  assert(!has_item(&g, I_GLOWDISK));
  add_item(&g, I_GLOWDISK, 1);
  assert(has_item(&g, I_GLOWDISK));

  /* Radiation climbs with every descent and then levels off. */
  int first = glow_descent_rads(&g);
  Game hotter = g;
  hotter.glow_trips = 3;
  assert(glow_descent_rads(&hotter) > first);
  hotter.glow_trips = 50;
  Game also_capped = hotter;
  also_capped.glow_trips = 6;
  assert(glow_descent_rads(&hotter) == glow_descent_rads(&also_capped));
}

static void test_content_integrity(void) {
  assert(NLOCATIONS_TOTAL == 11);
  for (int i = 0; i < NLOCATIONS_TOTAL; i++) {
    const Location *loc = LOCATIONS[i];
    assert(loc->id != NULL);
    assert(loc->nareas > 0 && loc->nareas <= 8);
    assert(find_area(loc, loc->entry) >= 0);

    for (int a = 0; a < loc->nareas; a++) {
      const Area *area = &loc->areas[a];
      assert(area->id != NULL && area->name != NULL);
      assert(area->desc != NULL || area->dyn_desc != NULL);
      assert(area->nexits >= 0 && area->nexits <= MAX_EXITS);
      assert(area->nactions <= MAX_ACTIONS);

      for (int e = 0; e < area->nexits; e++)
        assert(find_area(loc, area->exits[e].to_area) >= 0);

      for (int n = 0; n < area->nnpcs; n++) {
        int found = 0;
        for (int j = 0; j < loc->nnpcs; j++)
          if (strcmp(loc->npcs[j]->id, area->npcs[n]) == 0) found = 1;
        assert(found);
      }
      for (int it = 0; it < area->nitems; it++)
        assert(item_by_id(area->items[it]) >= 0);
    }
  }
}

static void test_story_tables(void) {
  assert(strcmp(quest_name(Q_chip), "Find a Water Chip") == 0);
  assert(quest_stage_text(Q_chip, 0) != NULL);
  assert(strcmp(flag_name(F_chip_returned), "chip_returned") == 0);

  Game g;
  memset(&g, 0, sizeof g);
  assert(F_shipment_quest < FLAG_COUNT);
  set_flag(&g, F_shipment_quest, 1);
  assert(player_flag(&g, F_shipment_quest));
  assert(Q_debt < QUEST_COUNT);
  advance_quest(&g, Q_debt, 3);
  assert(quest_stage(&g, Q_debt) == 3);
  assert(quest_stage_text(Q_debt, 3) != NULL && quest_stage_text(Q_debt, 3)[0]);
  for (int q = 0; q < QUEST_COUNT; q++)
    for (int stage = 1; stage <= 3; stage++)
      assert(quest_stage_text(q, stage) != NULL && quest_stage_text(q, stage)[0]);
}

int main(void) {
  test_base_skills();
  test_derived();
  test_xp_curve();
  test_perks();
  test_inventory();
  test_carry_weight();
  test_chems();
  test_reputation();
  test_later_area_content();
  test_mariposa_ruin();
  test_glow_trial();
  test_art_and_gates();
  test_saves_and_death();
  test_shop_restock();
  test_content_integrity();
  test_story_tables();
  printf("all rules tests passed\n");
  return 0;
}
