#ifndef ART_H
#define ART_H

/* Terminal paintings. Areas are keyed by "location:area", NPCs by their id.
   Unknown ids are silently ignored, so only the important ones need art. */
void art_area(const char *location, const char *area);
void art_portrait(const char *npc);

int art_has_area(const char *location, const char *area);
int art_has_portrait(const char *npc);

#endif
