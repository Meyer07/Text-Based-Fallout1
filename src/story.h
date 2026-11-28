#ifndef STORY_H
#define STORY_H

/* Every narrative switch in the game. Order defines the save format. */
#define FLAG_LIST(X) \
  X(briefed) X(locker_opened) X(left_vault) \
  X(seth_met) X(aradesh_met) X(tandi_quest) X(tandi_rescued) X(tandi_dead) \
  X(scorpion_quest) X(scorpions_dead) X(ian_joined) X(ian_dead) X(ian_paid) \
  X(vault15_visited) X(rats_dead) X(v15_scavenger) X(v15_terminal_read) X(v15_lockers) \
  X(killian_met) X(gizmo_quest) X(gizmo_evidence) X(gizmo_dead) X(killian_dead) \
  X(dogmeat_joined) X(dogmeat_dead) X(doc_morbid_dead) X(skulz_dead) \
  X(hub_visited) X(water_merchants_met) X(water_deal) X(caravan_quest) \
  X(caravans_solved) X(deathclaw_dead) X(decker_met) X(decker_dead) \
  X(loxley_met) X(necklace_taken) X(necklace_returned) X(jake_met) \
  X(necropolis_visited) X(set_met) X(pump_fixed) X(necro_vault_open) \
  X(chip_taken) X(mutants_awake) \
  X(bos_met) X(bos_trial_done) X(bos_elder_met) X(bos_quest) \
  X(power_armor_granted) X(mariposa_known) X(cathedral_known) \
  X(boneyard_visited) X(adytum_met) X(regulators_dead) X(blades_allied) \
  X(regulators_allied) X(gunrunners_met) X(followers_met) X(master_known) \
  X(mariposa_entered) X(vats_seen) X(fev_disk_taken) X(mariposa_destroyed) \
  X(cathedral_entered) X(cult_robes) X(master_met) X(master_dead) \
  X(master_joined) X(master_convinced) X(cathedral_destroyed) \
  X(chip_returned) X(master_resolved) X(vault_ending_seen) \
  X(chip_delivered_notice) X(tandi_home) X(gizmo_exposed) X(nightkin_dead) \
  X(shipment_quest) X(shipment_taken) X(shipment_returned) \
  X(doc_quest) X(doc_paid) X(trish_quest) X(debt_paid) X(debt_forgiven) \
  X(jake_quest) X(jake_parts_taken) X(jake_rewarded) \
  X(sample_quest) X(sample_filled) X(sample_returned) \
  X(scout_quest) X(subway_cleared) X(scout_tags_taken) X(scout_returned) \
  X(guns_quest) X(range_cleared) X(prototype_taken) X(prototype_returned) \
  X(patrol_quest) X(cells_clear) X(patrol_found) X(patrol_returned) \
  X(follower_quest) X(jules_found) X(follower_returned) X(fev_analyzed) \
  X(favor_killian) X(favor_razor) X(favor_rook) X(favor_vree) X(favor_nicole) \
  X(glow_quest) X(glow_disk_taken)

#define AS_ENUM(name) F_##name,
typedef enum { FLAG_LIST(AS_ENUM) FLAG_COUNT } FlagId;
#undef AS_ENUM

#define QUEST_LIST(X) \
  X(chip, "Find a Water Chip") \
  X(tandi, "Tandi of Shady Sands") \
  X(scorpions, "Radscorpions in the Cave") \
  X(gizmo, "Gizmo of Junktown") \
  X(caravans, "The Missing Caravans") \
  X(pump, "The Necropolis Pump") \
  X(bos, "The Brotherhood's Errand") \
  X(blades, "Adytum's War") \
  X(master, "The Master") \
  X(shipment, "Killian's Missing Shipment") \
  X(doc, "Doc Morbid's Back Room") \
  X(debt, "A Debt in Junktown") \
  X(jake, "Jake's Gun Parts") \
  X(sample, "The Water Sample") \
  X(scout, "The Blades' Scout") \
  X(guns, "The Gun Runners' Prototype") \
  X(patrol, "The Lost Patrol") \
  X(follower, "The Missing Follower") \
  X(glow, "The Glow")

#define AS_QUEST_ENUM(name, title) Q_##name,
typedef enum { QUEST_LIST(AS_QUEST_ENUM) QUEST_COUNT } QuestId;
#undef AS_QUEST_ENUM

typedef struct {
  const char *name;
  const char *stages[6];
} QuestInfo;

extern const char *FLAG_NAMES[FLAG_COUNT];
extern const QuestInfo QUEST_TABLE[QUEST_COUNT];

const char *flag_name(int id);
const char *quest_name(int id);
const char *quest_stage_text(int id, int stage);

#endif
