#include "reputation.h"
#include "game.h"
#include "ui.h"

#include <stdio.h>
#include <string.h>

#define AS_NAME(name, label) label,
const char *FACTION_NAMES[REP_COUNT] = { REP_LIST(AS_NAME) };
#undef AS_NAME

static int clamp100(int value) {
  if (value > 100) return 100;
  if (value < -100) return -100;
  return value;
}

int rep_value(const Game *g, int faction) {
  if (faction < 0 || faction >= REP_COUNT) return 0;
  return g->rep[faction];
}

int rep_at_least(const Game *g, int faction, int value) {
  return rep_value(g, faction) >= value;
}

const char *rep_label(int value) {
  if (value >= 75) return "Idolized";
  if (value >= 40) return "Liked";
  if (value >= 10) return "Accepted";
  if (value > -10) return "Neutral";
  if (value > -40) return "Shunned";
  if (value > -75) return "Hated";
  return "Vilified";
}

/* Companions only speak up when a standing changes rank, so the log does not
   fill with a line every time a quest nudges a number. */
static void companion_react(Game *g, int karma, int good) {
  if (g->companions[0].joined && !g->companions[0].dead) {
    if (karma)
      ui_event("companion", "%s", good
               ? "Ian: \"You did the decent thing. Do not let it become a habit you brag about.\""
               : "Ian: \"I have worked for worse people. Not many, though.\"");
    else
      ui_event("companion", "%s", good
               ? "Ian: \"They will remember this. Try to make sure it is for the right thing.\""
               : "Ian: \"Word travels. It always travels faster when it is bad.\"");
  }
  if (g->companions[1].joined && !g->companions[1].dead) {
    if (karma)
      ui_event("companion", "%s", good
               ? "Dogmeat presses his head against your hand."
               : "Dogmeat growls, low, at nothing in particular.");
    else
      ui_event("companion", "%s", good
               ? "Dogmeat's tail thumps once against the ground."
               : "Dogmeat's ears flatten. He does not look at you.");
  }
}

void rep_add(Game *g, int faction, int delta) {
  if (faction < 0 || faction >= REP_COUNT || delta == 0) return;
  int before = g->rep[faction];
  int after = clamp100(before + delta);
  if (after == before) return;
  g->rep[faction] = after;
  ui_event("info", "%s reputation %+d: %s.", FACTION_NAMES[faction], delta, rep_label(after));
  if (strcmp(rep_label(before), rep_label(after)) != 0)
    companion_react(g, 0, delta > 0);
}

void karma_add(Game *g, int delta) {
  if (delta == 0) return;
  int before = g->karma;
  int after = clamp100(before + delta);
  if (after == before) return;
  g->karma = after;
  ui_event("info", "Karma %+d: %s.", delta, karma_title(after));
  if (strcmp(karma_title(before), karma_title(after)) != 0)
    companion_react(g, 1, delta > 0);
}

const char *karma_title(int karma) {
  if (karma >= 75) return "Saint";
  if (karma >= 50) return "Guardian";
  if (karma >= 25) return "Good Samaritan";
  if (karma > -25) return "Wanderer";
  if (karma > -50) return "Opportunist";
  if (karma > -75) return "Scoundrel";
  return "Butcher";
}

void reputation_epitaph(const Game *g, char *buffer, size_t size) {
  int best = -1;
  int best_value = 0;
  for (int i = 0; i < REP_COUNT; i++) {
    if (g->rep[i] > best_value) {
      best_value = g->rep[i];
      best = i;
    }
  }
  if (best >= 0)
    snprintf(buffer, size, "The wasteland remembers you as the %s, and %s remembers you "
             "best of all: %s.", karma_title(g->karma), FACTION_NAMES[best],
             rep_label(best_value));
  else
    snprintf(buffer, size, "The wasteland remembers you as the %s. No town claims you, "
             "which is its own kind of freedom.", karma_title(g->karma));
}
