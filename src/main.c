#include "game.h"
#include "ui.h"

#include <stdbool.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <time.h>
#include <unistd.h>

static void title_screen(void) {
  ui_blank();
  printf("%s", ui_c(UI_CYAN));
  printf("  _____ __  __ _____   _____ ___  _     ____  _   _\n");
  printf(" |_   _|\\ \\/ /|  ___| |  ___/ _ \\| |   / __ \\| | | |\n");
  printf("   | |   \\  / | |_    | |_ | | | | |  | |  | | | | |\n");
  printf("   | |   /  \\ |  _|   |  _|| |_| | |__| |__| | |_| |\n");
  printf("   |_|  /_/\\_\\|_|     |_|   \\___/|_____\\____/ \\___/\n");
  printf("%s", ui_r());
  ui_blank();
  ui_text("An unofficial text-only reimagining of Fallout 1. The wasteland, the vault, the "
          "water chip - no graphics, no game files, just the terminal.");
}

static int pick_slot_for_load(void) {
  ui_heading("LOAD GAME");
  ui_text("Each slot holds one vault dweller.");
  int available = 0;
  char summary[160];
  for (int slot = 1; slot <= MAX_SLOTS; slot++) {
    if (!save_exists(slot)) {
      printf("  %s%d) Slot %d (empty)%s\n", ui_c(UI_GRAY), slot, slot, ui_r());
      continue;
    }
    if (save_summary(slot, summary, sizeof summary))
      ui_menu_item(slot, "Slot %d  %s%s%s", slot, ui_c(UI_GRAY), summary, ui_r());
    else
      ui_menu_item(slot, "Slot %d  unreadable", slot);
    available++;
  }
  if (available == 0) {
    ui_event("info", "No saved games yet.");
    return 0;
  }
  ui_menu_item(MAX_SLOTS + 1, "Back");
  int pick = ui_ask_number("> ", MAX_SLOTS + 1);
  if (pick <= 0 || pick == MAX_SLOTS + 1) return 0;
  return pick;
}

int main(int argc, char **argv) {
  bool color = isatty(STDOUT_FILENO) != 0;
  unsigned seed = (unsigned)time(NULL);
  for (int i = 1; i < argc; i++) {
    if (strcmp(argv[i], "--no-color") == 0 || strcmp(argv[i], "--plain") == 0)
      color = false;
    else if (strcmp(argv[i], "--color") == 0)
      color = true;
    else if (strcmp(argv[i], "--seed") == 0 && i + 1 < argc)
      seed = (unsigned)strtoul(argv[++i], NULL, 10);
  }

  srand(seed);
  ui_init(color);
  shops_init();

  Game game;
  memset(&game, 0, sizeof game);

  for (;;) {
    title_screen();
    ui_blank();
    ui_menu_item(1, "New dweller");
    ui_menu_item(2, "Load a vault dweller");
    ui_menu_item(3, "Quit");

    int pick = ui_ask_number("> ", 3);
    if (pick <= 0 || pick == 3) break;
    if (pick == 2) {
      int slot = pick_slot_for_load();
      if (slot == 0) continue;
      memset(&game, 0, sizeof game);
      if (!load_game(&game, slot)) {
        ui_event("bad", "That save could not be read.");
        continue;
      }
      ui_event("good", "Welcome back, %s.", game.p.name);
      game_run(&game);
      if (isatty(STDIN_FILENO)) ui_ask("\n  [enter] ");
      continue;
    }
    if (character_create(&game)) {
      game_run(&game);
      if (isatty(STDIN_FILENO)) ui_ask("\n  [enter] ");
    }
  }

  ui_blank();
  ui_text("Stay out of the glow.");
  return 0;
}
