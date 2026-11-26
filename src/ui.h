#ifndef UI_H
#define UI_H

#include <stdbool.h>

enum {
  UI_BOLD, UI_DIM, UI_RED, UI_GREEN, UI_YELLOW,
  UI_BLUE, UI_MAGENTA, UI_CYAN, UI_GRAY, UI_RESET
};

void ui_init(bool color);
bool ui_colors(void);
const char *ui_c(int code);   /* colour escape, or "" when colour is off */
const char *ui_r(void);

void ui_text(const char *text);            /* static prose, wrapped */
void ui_say(const char *fmt, ...);         /* formatted prose, wrapped */
void ui_heading(const char *fmt, ...);
void ui_rule(void);
void ui_blank(void);
void ui_event(const char *kind, const char *fmt, ...);
void ui_menu_item(int number, const char *fmt, ...);
void ui_art(const char *text);            /* prints a pre-drawn block, line by line */
int ui_width(void);

char *ui_ask(const char *prompt);          /* malloc'd trimmed line, NULL on EOF */
int ui_ask_number(const char *prompt, int max); /* -1 EOF, 0 back, 1..max */

#endif
