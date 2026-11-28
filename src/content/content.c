#include "content.h"
#include "ui.h"

const Location *LOCATIONS[] = {
  &loc_vault13,
  &loc_shady,
  &loc_vault15,
  &loc_junktown,
  &loc_hub,
  &loc_necropolis,
  &loc_bos,
  &loc_boneyard,
  &loc_mariposa,
  &loc_cathedral,
  &loc_glow,   /* appended so existing saves keep their area indices */
};

int NLOCATIONS_TOTAL = COUNT(LOCATIONS);

void content_random_encounter(Game *g, int danger) {
  int roll = dice_roll(100);

  if (danger <= 2 && roll <= 18) {
    ui_event("info", "A brahmin cart creaks out of the dust, its driver watching you with "
                     "the calm of a man who has been robbed before.");
    shop_open(g, &SHOP_TRADER);
    return;
  }

  if (danger >= 3 && player_flag(g, F_mutants_awake) && roll <= 55) {
    ui_event("combat", "Something big is standing in the road. Then something else.");
    if (danger >= 4 && dice_chance(35)) {
      const EnemyDef *group[] = { &E_MUTANT, &E_MUTANT, &E_NIGHTKIN };
      combat_start(g, group, 3, 7, NULL);
    } else {
      const EnemyDef *group[] = { &E_MUTANT, &E_MUTANT };
      combat_start(g, group, 2, 7, NULL);
    }
    return;
  }

  if (danger >= 2) {
    if (roll <= 30) {
      ui_event("combat", "Raiders come over the ridge at a run, shouting to each other.");
      const EnemyDef *group[] = { &E_RAIDER, &E_RAIDER, &E_RAIDER };
      combat_start(g, group, 3, 8, NULL);
      return;
    }
    if (roll <= 45) {
      ui_event("combat", "A pack of Khans blocks the road, engines idling.");
      const EnemyDef *group[] = { &E_KHAN, &E_KHAN };
      combat_start(g, group, 2, 7, NULL);
      return;
    }
  }

  if (roll <= 55) {
    ui_event("combat", "Giant rats boil out of a wrecked car, all teeth and hunger.");
    const EnemyDef *group[] = { &E_RAT, &E_RAT, &E_RAT };
    combat_start(g, group, 3, 4, NULL);
    return;
  }

  if (roll <= 70) {
    ui_event("combat", "Wild dogs circle you, low and silent.");
    const EnemyDef *group[] = { &E_DOG, &E_DOG };
    combat_start(g, group, 2, 5, NULL);
    return;
  }

  if (danger >= 2 && roll <= 80) {
    ui_event("combat", "A radscorpion clatters out from under a slab of concrete.");
    const EnemyDef *group[] = { &E_RADSCORPION };
    combat_start(g, group, 1, 4, NULL);
    return;
  }

  ui_event("info", "The road is empty. The wind moves a sheet of tin across the asphalt and "
                   "that is the only excitement for hours.");
}
