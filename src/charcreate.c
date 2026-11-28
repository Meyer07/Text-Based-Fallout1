#include "game.h"
#include "ui.h"

#include <stdio.h>
#include <stdlib.h>
#include <string.h>

static const char *SPECIAL_NAMES[7] = {
  "Strength", "Perception", "Endurance", "Charisma", "Intelligence", "Agility", "Luck",
};

static void show_special(const Special *s, int pool) {
  ui_blank();
  printf("  %sPoints left: %d%s\n", ui_c(UI_YELLOW), pool, ui_r());
  for (int i = 0; i < 7; i++)
    printf("  %s%d)%s %-13s %s%2d%s\n", ui_c(UI_BOLD), i + 1, ui_r(),
           SPECIAL_NAMES[i], ui_c(UI_CYAN), special_get(s, i), ui_r());
  printf("  %s8)%s Lower an attribute\n", ui_c(UI_BOLD), ui_r());
  printf("  %s9)%s Done\n", ui_c(UI_BOLD), ui_r());
}

static int choose_slot(const char *name) {
  int suggestion = 1;
  for (int slot = 1; slot <= MAX_SLOTS; slot++)
    if (!save_exists(slot)) { suggestion = slot; break; }

  for (;;) {
    ui_heading("SAVE SLOT");
    ui_text("Each vault dweller gets one save slot, so several people can share this "
            "machine. 'save', 'quicksave' and death restarts all use this dweller's slot.");
    for (int slot = 1; slot <= MAX_SLOTS; slot++) {
      char who[40];
      if (slot_dweller(slot, who, sizeof who))
        printf("  %s%d)%s Slot %d  %s%s%s\n", ui_c(UI_BOLD), slot, ui_r(), slot,
               ui_c(UI_CYAN), who, ui_r());
      else
        printf("  %s%d)%s Slot %d  %s(empty)%s\n", ui_c(UI_BOLD), slot, ui_r(), slot,
               ui_c(UI_GRAY), ui_r());
    }

    char prompt[96];
    snprintf(prompt, sizeof prompt, "Slot for %s (enter for %d): ", name, suggestion);
    int pick = ui_ask_number(prompt, MAX_SLOTS);
    if (pick < 0) return -1;
    if (pick == 0) pick = suggestion;
    if (pick < 1 || pick > MAX_SLOTS) continue;

    char who[40];
    if (slot_dweller(pick, who, sizeof who)) {
      ui_blank();
      printf("  %sSlot %d already holds %s.%s\n", ui_c(UI_YELLOW), pick, who, ui_r());
      ui_text("Creating a dweller here replaces that save, and there is no way back.");
      ui_menu_item(1, "Replace %s", who);
      ui_menu_item(2, "Choose another slot");
      int confirm = ui_ask_number("> ", 2);
      if (confirm < 0) return -1;
      if (confirm != 1) continue;
    }
    return pick;
  }
}

static int choose_difficulty(void) {
  ui_heading("DIFFICULTY");
  ui_text("The wasteland does not fight fair, and the numbers below decide how far "
          "combat leans your way: they shift your accuracy and damage up and the "
          "enemy's down. Difficulty is fixed once you enter the vault.");
  for (int i = 0; i < DIFF_COUNT; i++)
    ui_menu_item(i + 1, "%-7s %s", DIFFICULTY_TABLE[i].name, DIFFICULTY_TABLE[i].desc);
  int pick = ui_ask_number("Difficulty (enter for Normal): ", DIFF_COUNT);
  if (pick < 0) return -1;
  return pick == 0 ? DIFF_NORMAL : pick - 1;
}

static int choose_traits(int *traits) {
  int count = 0;
  for (;;) {
    ui_blank();
    printf("  %sTraits%s (choose up to two; they cannot be changed later)\n",
           ui_c(UI_BOLD), ui_r());
    for (int i = 0; i < TRAIT_COUNT; i++)
      printf("  %s%d)%s %-18s %s\n", ui_c(UI_BOLD), i + 1, ui_r(),
             TRAIT_TABLE[i].name, TRAIT_TABLE[i].desc);
    printf("  %s0)%s No more traits\n", ui_c(UI_BOLD), ui_r());

    int pick = ui_ask_number("Trait: ", TRAIT_COUNT);
    if (pick < 0) return -1;
    if (pick == 0) return count;

    int id = pick - 1;
    int duplicate = 0;
    for (int i = 0; i < count; i++)
      if (traits[i] == id) duplicate = 1;
    if (duplicate) {
      ui_event("warn", "You already have that trait.");
      continue;
    }
    traits[count++] = id;
    if (count == MAX_TRAITS) return count;
  }
}

static int choose_tags(int *tags) {
  int count = 0;
  for (;;) {
    ui_blank();
    printf("  %sTag skills%s (choose three; tagged skills are doubled)\n",
           ui_c(UI_BOLD), ui_r());
    for (int i = 0; i < SK_COUNT; i++)
      printf("  %s%2d)%s %-16s %s\n", ui_c(UI_BOLD), i + 1, ui_r(),
             SKILL_TABLE[i].name, SKILL_TABLE[i].desc);
    int pick = ui_ask_number("Tag skill: ", SK_COUNT);
    if (pick < 0) return -1;
    if (pick == 0) continue;

    int id = pick - 1;
    int duplicate = 0;
    for (int i = 0; i < count; i++)
      if (tags[i] == id) duplicate = 1;
    if (duplicate) {
      ui_event("warn", "That skill is already tagged.");
      continue;
    }
    tags[count++] = id;
    if (count == MAX_TAGS) return count;
  }
}

int character_create(Game *g) {
  ui_heading("CHARACTER CREATION");
  ui_text("You are a vault dweller. The vault has kept you alive; the wasteland will decide "
          "what you become. Distribute your attributes, pick your traits, and choose what "
          "you are good at.");

  char *name = ui_ask("Name (enter for Dweller): ");
  if (!name) return 0;
  if (*name == '\0') {
    free(name);
    name = strdup("Dweller");
  }

  int slot = choose_slot(name);
  if (slot < 0) { free(name); return 0; }

  ui_blank();
  printf("  %s1)%s Male\n", ui_c(UI_BOLD), ui_r());
  printf("  %s2)%s Female\n", ui_c(UI_BOLD), ui_r());
  int sex_pick = ui_ask_number("Sex: ", 2);
  if (sex_pick < 0) { free(name); return 0; }
  int sex = sex_pick == 2 ? 1 : 0;

  int difficulty = choose_difficulty();
  if (difficulty < 0) { free(name); return 0; }

  Special s = { 5, 5, 5, 5, 5, 5, 5 };
  int pool = 5;

  for (;;) {
    show_special(&s, pool);
    int pick = ui_ask_number("Raise which attribute? ", 9);
    if (pick < 0) { free(name); return 0; }
    if (pick >= 1 && pick <= 7) {
      int index = pick - 1;
      if (pool <= 0) {
        ui_event("warn", "You have no points left. Lower something or finish.");
      } else if (special_get(&s, index) >= 10) {
        ui_event("warn", "That attribute is already at 10.");
      } else {
        special_set(&s, index, special_get(&s, index) + 1);
        pool--;
      }
    } else if (pick == 8) {
      ui_blank();
      for (int i = 0; i < 7; i++)
        printf("  %s%d)%s %-13s %d\n", ui_c(UI_BOLD), i + 1, ui_r(),
               SPECIAL_NAMES[i], special_get(&s, i));
      int lower = ui_ask_number("Lower which? (0 cancel): ", 7);
      if (lower >= 1 && lower <= 7) {
        int index = lower - 1;
        if (special_get(&s, index) <= 1) {
          ui_event("warn", "That attribute cannot go lower.");
        } else {
          special_set(&s, index, special_get(&s, index) - 1);
          pool++;
        }
      }
    } else if (pick == 9) {
      if (pool != 0) {
        ui_event("warn", "You still have %d points to spend.", pool);
        continue;
      }
      break;
    }
  }

  int traits[MAX_TRAITS];
  int ntraits = choose_traits(traits);
  if (ntraits < 0) { free(name); return 0; }

  int tags[MAX_TAGS];
  int ntags = choose_tags(tags);
  if (ntags < 0) { free(name); return 0; }
  while (ntags < MAX_TAGS) tags[ntags++] = 0;

  if (traits[0] == TR_BRUISER || (ntraits > 1 && traits[1] == TR_BRUISER)) {
    s.strength = s.strength + 2 > 10 ? 10 : s.strength + 2;
  }
  if (traits[0] == TR_SMALL_FRAME || (ntraits > 1 && traits[1] == TR_SMALL_FRAME)) {
    s.agility = s.agility + 1 > 10 ? 10 : s.agility + 1;
  }

  ui_heading("SUMMARY");
  printf("  %s%s%s, %s\n", ui_c(UI_BOLD), name, ui_r(), sex == 0 ? "male" : "female");
  printf("  %-13s %s%s%s\n", "Difficulty", ui_c(UI_CYAN),
         DIFFICULTY_TABLE[difficulty].name, ui_r());
  printf("  %-13s %s%d%s\n", "Save slot", ui_c(UI_CYAN), slot, ui_r());
  for (int i = 0; i < 7; i++)
    printf("  %-13s %s%2d%s\n", SPECIAL_NAMES[i], ui_c(UI_CYAN), special_get(&s, i), ui_r());
  ui_blank();
  printf("  Traits: ");
  if (ntraits == 0) printf("none");
  for (int i = 0; i < ntraits; i++) printf("%s%s", i ? ", " : "", TRAIT_TABLE[traits[i]].name);
  printf("\n  Tagged: ");
  for (int i = 0; i < MAX_TAGS; i++) printf("%s%s", i ? ", " : "", SKILL_TABLE[tags[i]].name);
  printf("\n");

  ui_blank();
  printf("  %s1)%s Begin\n", ui_c(UI_BOLD), ui_r());
  printf("  %s2)%s Start over\n", ui_c(UI_BOLD), ui_r());
  int confirm = ui_ask_number("> ", 2);
  if (confirm != 1) { free(name); return 0; }

  game_new(g, name, sex, s, traits, ntraits, tags);
  g->difficulty = difficulty;
  g->last_slot = slot;   /* this dweller's slot: bare save/load and death restart use it */
  free(name);
  return 1;
}
