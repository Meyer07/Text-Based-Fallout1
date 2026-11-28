#include "game.h"
#include "ui.h"

#include <stdio.h>

static void slide(const char *title, const char *text) {
  ui_blank();
  printf("  %s%s%s\n", ui_c(UI_BOLD), title, ui_r());
  ui_text(text);
}

/* A short account of the fight that killed you, drawn from the combat state
   that is still sitting in the game when the death screen is reached. */
static void death_recap(const Game *g) {
  if (g->combat.n <= 0) return;
  int total = g->combat.n;
  int downed = 0;
  for (int i = 0; i < total; i++)
    if (!g->combat.enemies[i].alive) downed++;
  int standing = total - downed;
  int round = g->combat.round > 0 ? g->combat.round : 1;

  if (g->combat.killer) {
    ui_say("The %s landed the last hit in round %d, %d damage past your guard.",
           g->combat.killer, round, g->combat.killer_damage);
  } else {
    ui_say("The fight lasted %d round%s.", round, round == 1 ? "" : "s");
  }

  if (downed == 0)
    ui_text("You did not take one of them with you.");
  else if (standing == 0)
    ui_say("You took all %d of them with you, and died before you could enjoy it.", total);
  else
    ui_say("You took %d of the %d with you. %d still stood.", downed, total, standing);
}

void endings_run(Game *g) {
  if (g->last_ending == 5) return; /* quit to title */

  if (g->game_over == OVER_WATER) {
    ui_heading("VAULT 13");
    ui_text("The last of Vault 13's water runs out on a Tuesday. The Overseer orders the "
            "reservoirs sealed and the dwellers to their quarters. Without the chip, the "
            "vault becomes a tomb with a very good door.");
    ui_text("You are still alive out in the wasteland. That is not the same as winning.");
    g->finished = 1;
    return;
  }

  if (g->game_over == OVER_DEATH) {
    ui_heading("YOU DIED");
    ui_say("You fell on day %d, in %s. The wasteland does not mark the place.",
           g->day > 0 ? g->day : 1, LOCATIONS[g->loc]->name);
    death_recap(g);

    if (g->last_slot > 0 && save_exists(g->last_slot)) {
      int slot = g->last_slot;
      ui_blank();
      ui_text("The save you made is still on the disk, and the wasteland is not done "
              "with you yet.");
      ui_menu_item(1, "Restart from slot %d", slot);
      ui_menu_item(2, "Accept your fate");
      if (ui_ask_number("> ", 2) == 1) {
        if (restart_from_save(g)) {
          ui_event("good", "You wake up in %s. Slot %d loaded.", game_area(g)->name, slot);
          return;
        }
        ui_event("bad", "That save could not be read.");
      }
    }

    ui_text("Vault 13 waits for a water chip that will never arrive.");
    g->finished = 1;
    return;
  }

  if (g->game_over == OVER_JOINED_MASTER) {
    ui_heading("THE MASTER'S DREAM");
    ui_text("You kneel in the Cathedral's flooded nave and the Master's voice fills your "
            "skull like warm static. You are dipped in the vats and remade. When you rise, "
            "the old world is somebody else's memory.");
    ui_text("The Master's army marches on the scattered towns. Vault 13's door is opened. "
            "You are there when it happens, and you do not feel anything about it.");
    g->finished = 1;
    return;
  }

  if (g->last_ending != 4) {
    g->finished = 1;
    return;
  }

  ui_heading("EPILOGUE");
  ui_text("The Cathedral burns behind you. By the time the smoke clears, the Master's army "
          "is a rumour with no teeth.");

  if (player_flag(g, F_chip_returned)) {
    slide("VAULT 13", "You bring the water chip home. The reservoirs fill, the dwellers "
          "drink, and the Overseer calls you a hero in the same tone he uses for inventory "
          "reports.");
    slide("THE VAULT DWELLER", "A week later the Overseer calls you into his office. The "
          "vault cannot risk another outsider, he says. You are thanked, decorated, and "
          "walked to the door. The blast door closes behind you and does not open again.");
  } else {
    slide("VAULT 13", "Vault 13 never gets its water chip. The Master is dead, but so is "
          "everybody you grew up with. The door stays sealed.");
  }

  if (player_flag(g, F_tandi_rescued)) {
    slide("SHADY SANDS", "Tandi grows up to lead Shady Sands, then to lead a council of "
          "towns, then to be the closest thing the wasteland has to a government. She never "
          "calls herself a hero. She remembers the stranger who came back for her.");
  } else if (player_flag(g, F_tandi_dead)) {
    slide("SHADY SANDS", "Aradesh goes quiet after Tandi's death. Shady Sands survives, but "
          "the town that raised her never quite forgives the wasteland for taking her.");
  }

  if (player_flag(g, F_gizmo_dead)) {
    slide("JUNKTOWN", "Killian Darkwater hangs Gizmo's men from the town sign and Junk town "
          "becomes a place where the law is thin but real. The casino is now a school.");
  } else if (player_flag(g, F_killian_dead)) {
    slide("JUNKTOWN", "With Killian gone, Gizmo owns Junktown without ever holding office. "
          "The casino stays open. So does the meat shop.");
  } else {
    slide("JUNKTOWN", "Junktown keeps its uneasy balance. Killian wears a badge and Gizmo "
          "wears a suit, and nobody wins for long.");
  }

  if (player_flag(g, F_water_deal)) {
    slide("THE HUB", "The Water Merchants keep their bargain. Caravans roll out of the Hub "
          "with full tanks and hired guns, and the town grows fat on thirst.");
  } else if (player_flag(g, F_caravans_solved)) {
    slide("THE HUB", "The caravan route reopens. The Hub's merchants credit a stranger with "
          "the death of the deathclaw, and the price of a water tanker comes down.");
  }

  if (player_flag(g, F_pump_fixed)) {
    slide("NECROPOLIS", "The pump runs again. For the first time in decades, Necropolis has "
          "water that does not glow. The ghouls remember who fixed it.");
  } else {
    slide("NECROPOLIS", "The ghouls of Necropolis keep dying of thirst in a city built over "
          "a working aquifer. Nobody comes to fix it.");
  }

  if (player_flag(g, F_bos_trial_done)) {
    slide("THE BROTHERHOOD OF STEEL", "The Brotherhood opens its bunker a little wider. "
          "Their scribes copy what you saw at Mariposa and argue about it for years.");
  }

  if (player_flag(g, F_mariposa_destroyed)) {
    slide("MARIPOSA", "The base that made the Master's soldiers is a crater, and the vats "
          "went with it. No more super mutants will be dipped in that dark. A Brotherhood "
          "patrol goes to look at the hole, and comes back without saying much about it.");
  }

  if (player_flag(g, F_patrol_returned)) {
    slide("THE LOST PATROL", "Vree reads the names of Knight Varus's patrol into the "
          "Brotherhood's log, all six of them, and closes the file. The next patrol sent to "
          "Mariposa goes in with heavier armor and a better map, because of what you carried "
          "back.");
  }

  if (player_flag(g, F_blades_allied)) {
    slide("ADYTUM", "The Blades and the Regulators are forced to talk. It is not peace, but "
          "it is a season without knives in the dark, and the gardens come back.");
  } else if (player_flag(g, F_regulators_dead)) {
    slide("ADYTUM", "Adytum belongs to the Blades now. The Regulators hang from the walls "
          "they used to patrol. Order, of a kind.");
  } else if (player_flag(g, F_regulators_allied)) {
    slide("ADYTUM", "Adytum stays under the Regulators' boot. The Blades are gone, and the "
          "town gets very quiet after dark.");
  }

  if (player_flag(g, F_scout_returned)) {
    slide("THE BLADES", "Tomas is buried in the lot behind the library, with his tags on a "
          "nail above the bedroll he used. Razor does not say thank you. She says his name, "
          "which from her is worth more.");
  }

  if (player_flag(g, F_prototype_returned)) {
    slide("THE GUN RUNNERS", "Rook's prototype goes into production in a shed full of "
          "scrap and swearing. The Gun Runners start selling a rifle that can be repaired "
          "with a screwdriver and a bad temper, and they remember who brought the receiver "
          "back.");
  }

  if (player_flag(g, F_master_convinced)) {
    slide("THE MASTER", "You did not kill the Master. You showed him the Mariposa logs and "
          "let him read what he had become. The Cathedral emptied itself that night. Some "
          "victories are arguments won in a flooded room.");
  } else if (player_flag(g, F_master_dead)) {
    slide("THE MASTER", "The Master died in the dark beneath the Cathedral, and the thing he "
          "was building died with him. The super mutants that survive scatter into the "
          "wastes, leaderless and slowly human again.");
  } else if (player_flag(g, F_cathedral_destroyed)) {
    slide("THE MASTER", "The Cathedral came down in fire and concrete. Not everyone inside "
          "understood what they were part of. You try not to think about that.");
  }

  if (player_flag(g, F_follower_returned)) {
    slide("THE FOLLOWERS", "Jules goes back to the library and does not write about the "
          "Cathedral. He writes about the people who came out of it instead. Nicole files it "
          "under history, which in the Followers' library is the highest shelf.");
  }

  {
    char epitaph[512];
    reputation_epitaph(g, epitaph, sizeof epitaph);
    slide("YOUR NAME IN THE WASTELAND", epitaph);
  }

  if (g->companions[0].joined && !g->companions[0].dead)
    slide("IAN", "Ian takes his share of the caps and walks north. He says he has a sister "
          "somewhere. He says it the way people say things they do not believe.");
  if (g->companions[1].joined && !g->companions[1].dead)
    slide("DOGMEAT", "The dog follows you as far as the Vault 13 cave, then stops. It turns "
          "three times, lies down in the dust, and waits for you to come back out.");

  ui_blank();
  ui_rule();
  ui_text("The wasteland is still there. It always is.");
  ui_blank();
  printf("  %s%s%s, level %d, %d kills, %d caps, %d days out.\n",
         ui_c(UI_BOLD), g->p.name, ui_r(), g->p.level, g->p.kills, g->p.caps, g->day);
  printf("  %sTHE END%s\n", ui_c(UI_CYAN), ui_r());
  g->finished = 1;
}
