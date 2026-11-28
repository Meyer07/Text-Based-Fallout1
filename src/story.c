#include "story.h"

#include <stddef.h>
#include <string.h>

#define AS_NAME(name) #name,
const char *FLAG_NAMES[FLAG_COUNT] = { FLAG_LIST(AS_NAME) };
#undef AS_NAME

const QuestInfo QUEST_TABLE[QUEST_COUNT] = {
  [Q_chip] = {
    "Find a Water Chip",
    {
      "The Overseer needs a water purification chip, and Vault 13 has 150 days of water.",
      "The chip is not in Vault 15. Traders speak of a vault beneath Necropolis.",
      "You have the water chip. Bring it home to Vault 13.",
      "Vault 13's water supply is saved. The wasteland still needs saving from the Master.",
      NULL, NULL,
    },
  },
  [Q_tandi] = {
    "Tandi of Shady Sands",
    {
      "Aradesh's daughter Tandi was taken by raiders. The Khans camp east of town.",
      "Tandi is free and back in Shady Sands.",
      NULL, NULL, NULL, NULL,
    },
  },
  [Q_scorpions] = {
    "Radscorpions in the Cave",
    {
      "Seth wants the radscorpions cleared out of the cave west of Shady Sands.",
      "The radscorpions are dead. Seth owes you.",
      "Seth has paid and the cave is safe to use again.",
      NULL, NULL, NULL,
    },
  },
  [Q_gizmo] = {
    "Gizmo of Junktown",
    {
      "Killian Darkwater believes Gizmo is running the town's crime. He wants proof.",
      "You have evidence that Gizmo is a crime boss. Bring it to Killian.",
      "Gizmo's operation is finished.",
      "Killian has paid the bounty and Junktown is quieter for it.",
      NULL, NULL,
    },
  },
  [Q_caravans] = {
    "The Missing Caravans",
    {
      "Caravans are vanishing near the Hub. Something in a cave is eating them.",
      "The deathclaw is dead and the caravan route is open.",
      "Butch has paid the bounty and the northern route is running again.",
      NULL, NULL, NULL,
    },
  },
  [Q_pump] = {
    "The Necropolis Pump",
    {
      "Necropolis is dying of thirst. Set wants the old water pump repaired.",
      "The pump runs again. The ghouls of Necropolis will remember you.",
      "The pump holds. Necropolis has water for the first time in years.",
      NULL, NULL, NULL,
    },
  },
  [Q_bos] = {
    "The Brotherhood's Errand",
    {
      "The Brotherhood wants proof of what is happening at Mariposa Military Base.",
      "You have been inside Mariposa. Tell the Elder what you saw.",
      "The Brotherhood has named you an initiate and armed you for the Cathedral.",
      "The Elder has your report. The Brotherhood is moving against the Master.",
      NULL, NULL,
    },
  },
  [Q_blades] = {
    "Adytum's War",
    {
      "The Blades and the Regulators are one insult away from a massacre.",
      "Adytum's war is settled, one way or another.",
      "Adytum has a future again, and the Blades remember who made it possible.",
      NULL, NULL, NULL,
    },
  },
  [Q_master] = {
    "The Master",
    {
      "The Master is building an army of super mutants in the Cathedral and Mariposa.",
      "Mariposa is finished. The Master waits beneath the Cathedral.",
      "The Cathedral has fallen. Return to Vault 13 and tell the Overseer.",
      "The Master is no longer a threat. Return to Vault 13.",
      NULL,
    },
  },
  [Q_shipment] = {
    "Killian's Missing Shipment",
    {
      "A crate of medical supplies vanished from Killian's north road. The Skulz likely took it.",
      "You found the crate in the wrecked car behind Gizmo's casino.",
      "Killian has his medicine, and Junktown's clinic will stay open another month.",
      "Killian paid the reward. The clinic has its supplies.",
      NULL, NULL,
    },
  },
  [Q_doc] = {
    "Doc Morbid's Back Room",
    {
      "Killian says people go into Doc Morbid's back room and do not come out.",
      "The back room is clear. Whatever the doctor was doing there is finished.",
      "Killian has the whole story, and paid for it.",
      "Doc Morbid is dead and Killian has closed the case.",
      NULL, NULL,
    },
  },
  [Q_debt] = {
    "A Debt in Junktown",
    {
      "Trish's brother owes Gizmo a hundred caps, and Gizmo's men are collecting in broken bones.",
      "You agreed to speak to Gizmo about the debt.",
      "The debt is settled. Trish can stop hiding in the alley.",
      "Trish and her brother are out of Gizmo's reach.",
      NULL, NULL,
    },
  },
  [Q_jake] = {
    "Jake's Gun Parts",
    {
      "Jake lost a crate of pre-war gun parts when a caravan was taken in the cave east of the Hub.",
      "You recovered the gun parts from the caravan wreckage.",
      "Jake has his parts and paid you for the trouble.",
      "Jake paid the bounty and the parts are back on his bench.",
      NULL, NULL,
    },
  },
  [Q_sample] = {
    "The Water Sample",
    {
      "Martha wants a sample of the water under Necropolis, to prove what the ghouls are drinking.",
      "The vial is full. Bring it back to the Water Merchants in the Hub.",
      "Martha has her sample. The Water Merchants owe you a favor.",
      "Martha paid for the sample. The Water Merchants have their leverage.",
      NULL, NULL,
    },
  },
  [Q_scout] = {
    "The Blades' Scout",
    {
      "Razor sent a scout named Tomas into the old subway under Adytum. He has not come back.",
      "Razor sent a scout named Tomas into the old subway under Adytum. He has not come back.",
      "You found Tomas's tags among the ghouls. Razor will want them.",
      "Razor has the tags. The Blades can bury their scout properly.",
      "Tomas is buried, and the Blades remember who brought him home.",
      NULL,
    },
  },
  [Q_guns] = {
    "The Gun Runners' Prototype",
    {
      "Rook lost a prototype receiver when radscorpions took the test range east of the Gun Runners.",
      "Rook lost a prototype receiver when radscorpions took the test range east of the Gun Runners.",
      "The receiver is in the wrecked testing shed, and the scorpions are dead.",
      "Rook has the prototype back, and the Gun Runners owe you a rifle.",
      "The prototype is on Rook's bench, rebuilt into a rifle with your name on the receipt.",
      NULL,
    },
  },
  [Q_patrol] = {
    "The Lost Patrol",
    {
      "A Brotherhood patrol under Knight Varus went to Mariposa and stopped reporting.",
      "A Brotherhood patrol under Knight Varus went to Mariposa and stopped reporting.",
      "You freed the patrol's prisoners and found the holotags in the detention level.",
      "Vree has the holotags. The Brotherhood knows its patrol did not simply desert.",
      "Vree has logged the patrol's fate and paid you for the truth.",
      NULL,
    },
  },
  [Q_glow] = {
    "The Glow",
    {
      "The Brotherhood's gatekeeper wants proof: something worth carrying out of the Glow.",
      "You have the annex's technical readout. Take it back to the bunker gate.",
      "The gatekeeper accepted the readout. The Brotherhood has opened its door.",
      NULL, NULL, NULL,
    },
  },
  [Q_follower] = {
    "The Missing Follower",
    {
      "Jules went into the Cathedral three weeks ago and stopped writing. Nicole wants him back.",
      "Jules went into the Cathedral three weeks ago and stopped writing. Nicole wants him back.",
      "Jules is out of the Cathedral and walking back to the library.",
      "Nicole has her follower back, and the Followers will remember it.",
      "Jules is back at the library, already arguing about books again.",
      NULL,
    },
  },
};

const char *flag_name(int id) {
  if (id < 0 || id >= FLAG_COUNT) return "?";
  return FLAG_NAMES[id];
}

const char *quest_name(int id) {
  if (id < 0 || id >= QUEST_COUNT) return "?";
  return QUEST_TABLE[id].name;
}

const char *quest_stage_text(int id, int stage) {
  if (id < 0 || id >= QUEST_COUNT) return "";
  if (stage < 0) stage = 0;
  if (stage > 5) stage = 5;
  while (stage > 0 && !QUEST_TABLE[id].stages[stage]) stage--;
  return QUEST_TABLE[id].stages[stage] ? QUEST_TABLE[id].stages[stage] : "";
}
