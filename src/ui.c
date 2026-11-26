#include "ui.h"

#include <stdarg.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>

static const char *COLOURS[] = {
  [UI_BOLD] = "\x1b[1m",
  [UI_DIM] = "\x1b[2m",
  [UI_RED] = "\x1b[31m",
  [UI_GREEN] = "\x1b[32m",
  [UI_YELLOW] = "\x1b[33m",
  [UI_BLUE] = "\x1b[34m",
  [UI_MAGENTA] = "\x1b[35m",
  [UI_CYAN] = "\x1b[36m",
  [UI_GRAY] = "\x1b[90m",
  [UI_RESET] = "\x1b[0m",
};

static bool colours_enabled = false;

void ui_init(bool color) { colours_enabled = color; }
bool ui_colors(void) { return colours_enabled; }

const char *ui_c(int code) {
  if (!colours_enabled) return "";
  if (code < 0 || code > UI_RESET) return "";
  return COLOURS[code];
}

const char *ui_r(void) { return colours_enabled ? COLOURS[UI_RESET] : ""; }

int ui_width(void) {
  int cols = 80;
#ifdef TIOCGWINSZ
  /* stdout is not always a tty in scripts; keep the default then. */
#endif
  const char *env = getenv("COLUMNS");
  if (env) {
    int n = atoi(env);
    if (n >= 48) cols = n;
  }
  if (cols > 100) cols = 100;
  if (cols < 48) cols = 48;
  return cols;
}

/* Prints one word-wrapped paragraph block. */
static void print_block(const char *text, int width, const char *indent) {
  if (!text) return;
  const char *p = text;
  while (*p) {
    while (*p == '\n') {
      putchar('\n');
      p++;
    }
    if (!*p) break;

    const char *end = strchr(p, '\n');
    size_t len = end ? (size_t)(end - p) : strlen(p);

    /* trim trailing spaces */
    while (len > 0 && (p[len - 1] == ' ' || p[len - 1] == '\t' || p[len - 1] == '\r')) len--;
    const char *q = p;
    size_t qlen = len;
    while (qlen > 0 && (*q == ' ' || *q == '\t')) { q++; qlen--; }

    if (qlen == 0) {
      putchar('\n');
    } else {
      size_t start = 0;
      int line = 0;
      fputs(indent, stdout);
      for (size_t i = 0; i <= qlen; i++) {
        if (i == qlen || q[i] == ' ' || q[i] == '\t') {
          size_t wordlen = i - start;
          bool fits = (line == 0 ? (int)wordlen : line + 1 + (int)wordlen) <= width;
          if (line > 0 && !fits) {
            putchar('\n');
            fputs(indent, stdout);
            line = 0;
          }
          if (line > 0) { putchar(' '); line++; }
          fwrite(q + start, 1, wordlen, stdout);
          line += (int)wordlen;
          while (i + 1 < qlen && (q[i + 1] == ' ' || q[i + 1] == '\t')) i++;
          start = i + 1;
        }
      }
      putchar('\n');
    }
    p = end ? end + 1 : p + len;
  }
}

void ui_text(const char *text) {
  if (!text) return;
  int width = ui_width() - 4;
  print_block(text, width, "  ");
}

void ui_say(const char *fmt, ...) {
  char buffer[4096];
  va_list args;
  va_start(args, fmt);
  vsnprintf(buffer, sizeof buffer, fmt, args);
  va_end(args);
  ui_text(buffer);
}

void ui_heading(const char *fmt, ...) {
  char buffer[512];
  va_list args;
  va_start(args, fmt);
  vsnprintf(buffer, sizeof buffer, fmt, args);
  va_end(args);

  int width = ui_width();
  int len = (int)strlen(buffer) + 2;
  int fill = width - len - 2;
  if (fill < 0) fill = 0;
  printf("\n%s-%s ", ui_c(UI_CYAN), buffer);
  for (int i = 0; i < fill; i++) putchar('-');
  printf("%s\n", ui_r());
}

void ui_rule(void) {
  int width = ui_width();
  if (width > 64) width = 64;
  printf("  %s", ui_c(UI_GRAY));
  for (int i = 0; i < width - 4; i++) putchar('*');
  printf("%s\n", ui_r());
}

void ui_blank(void) { putchar('\n'); }

void ui_event(const char *kind, const char *fmt, ...) {
  char buffer[2048];
  va_list args;
  va_start(args, fmt);
  vsnprintf(buffer, sizeof buffer, fmt, args);
  va_end(args);

  const char *colour = ui_c(UI_CYAN);
  const char *mark = ">";
  if (strcmp(kind, "good") == 0) { colour = ui_c(UI_GREEN); mark = "+"; }
  else if (strcmp(kind, "bad") == 0) { colour = ui_c(UI_RED); mark = "!"; }
  else if (strcmp(kind, "warn") == 0) { colour = ui_c(UI_YELLOW); mark = "?"; }
  else if (strcmp(kind, "loot") == 0) { colour = ui_c(UI_YELLOW); mark = "*"; }
  else if (strcmp(kind, "combat") == 0) { colour = ui_c(UI_RED); mark = "x"; }
  else if (strcmp(kind, "system") == 0) { colour = ui_c(UI_GRAY); mark = ":"; }
  else if (strcmp(kind, "companion") == 0) { colour = ui_c(UI_MAGENTA); mark = "~"; }

  printf("  %s%s%s ", colour, mark, ui_r());
  print_block(buffer, ui_width() - 6, "");
}

void ui_menu_item(int number, const char *fmt, ...) {
  char buffer[1024];
  va_list args;
  va_start(args, fmt);
  vsnprintf(buffer, sizeof buffer, fmt, args);
  va_end(args);
  printf("  %s%d)%s %s\n", ui_c(UI_BOLD), number, ui_r(), buffer);
}

void ui_art(const char *text) {
  if (!text) return;
  const char *p = text;
  while (*p) {
    const char *end = strchr(p, '\n');
    size_t len = end ? (size_t)(end - p) : strlen(p);
    printf("  %s%.*s%s\n", ui_c(UI_CYAN), (int)len, p, ui_r());
    p += len + (end ? 1 : 0);
  }
  ui_blank();
}

char *ui_ask(const char *prompt) {
  if (prompt) {
    fputs(prompt, stdout);
    fflush(stdout);
  }
  char *line = NULL;
  size_t cap = 0;
  ssize_t n = getline(&line, &cap, stdin);
  if (n < 0) {
    free(line);
    return NULL;
  }
  while (n > 0 && (line[n - 1] == '\n' || line[n - 1] == '\r')) line[--n] = '\0';
  char *start = line;
  while (*start == ' ' || *start == '\t') start++;
  char *out = strdup(start);
  free(line);
  return out;
}

int ui_ask_number(const char *prompt, int max) {
  for (;;) {
    char *answer = ui_ask(prompt ? prompt : "> ");
    if (!answer) return -1;
    if (*answer == '\0') {
      free(answer);
      return 0;
    }
    char *end = NULL;
    long value = strtol(answer, &end, 10);
    if (end && *end == '\0' && value >= 0 && value <= max) {
      free(answer);
      return (int)value;
    }
    free(answer);
    ui_event("bad", "Enter a number from 0 to %d, or press enter to go back.", max);
  }
}
