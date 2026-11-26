#ifndef REPUTATION_H
#define REPUTATION_H

#include <stddef.h>

/* Factions that keep score. Order defines the save format. */
#define REP_LIST(X) \
  X(JUNKTOWN, "Junktown") \
  X(HUB, "The Hub") \
  X(NECROPOLIS, "Necropolis") \
  X(BOS, "Brotherhood of Steel") \
  X(ADYTUM, "Adytum") \
  X(GUNRUNNERS, "Gun Runners") \
  X(FOLLOWERS, "Followers of the Apocalypse")

#define AS_REP_ENUM(name, label) REP_##name,
typedef enum { REP_LIST(AS_REP_ENUM) REP_COUNT } RepId;
#undef AS_REP_ENUM

struct Game;

extern const char *FACTION_NAMES[REP_COUNT];

/* Values run from -100 to 100. */
void rep_add(struct Game *g, int faction, int delta);
int rep_value(const struct Game *g, int faction);
const char *rep_label(int value);

/* Convenience test used by reputation-gated dialogue. */
int rep_at_least(const struct Game *g, int faction, int value);

/* Personal morality, -100 to 100, independent of any faction. */
void karma_add(struct Game *g, int delta);
const char *karma_title(int karma);

/* One sentence summarising how the wasteland remembers the player. */
void reputation_epitaph(const struct Game *g, char *buffer, size_t size);

#endif
