#ifndef CHEMS_H
#define CHEMS_H

struct Game;

typedef enum {
  CHEM_NONE = 0,
  CHEM_JET, CHEM_PSYCHO, CHEM_BUFFOUT, CHEM_MENTATS, CHEM_RADX,
  CHEM_COUNT
} ChemId;

const char *chem_name(int chem);
int chem_duration(int chem);
void chem_use(struct Game *g, int chem, int addiction_chance);
void chem_update(struct Game *g);
void chem_cure_all(struct Game *g);
int chem_addicted_count(const struct Game *g);
void chem_apply_rads(struct Game *g, int rads);

#endif
