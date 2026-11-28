#ifndef GAME_H
#define GAME_H

#include <stddef.h>

#include "player.h"
#include "reputation.h"
#include "rules.h"
#include "story.h"

#define MAX_SLOTS 3
#define MAX_ENEMIES 6
#define MAX_LOCATIONS 12
#define MAX_AREAS 160
#define MAX_COMPANIONS 2
#define MAX_DROPPED 64
#define MAX_ACTIONS 8
#define MAX_EXITS 8
#define SHOP_RESTOCK_DAYS 7   /* traders restore their opening shelves this often */

#define MODE_AREA 0
#define MODE_WORLDMAP 1

#define OVER_NONE 0
#define OVER_DEATH 1
#define OVER_WATER 2
#define OVER_JOINED_MASTER 3

typedef struct EnemyDef {
  const char *id;
  const char *name;
  int hp;
  int ac;
  int dt;
  int dr;
  int skill;
  int weapon;       /* ItemId, or I_NONE for a natural/melee attack */
  int dmg_min;
  int dmg_max;
  int xp;
  int caps_min;
  int caps_max;
  int loot_item;
  int loot_chance;
  int sequence;
  int poison;
} EnemyDef;

typedef struct {
  const EnemyDef *def;
  int hp;
  int max_hp;
  int alive;
  int stun;
  int crippled;
} Enemy;

typedef struct Game Game;

typedef struct {
  Enemy enemies[MAX_ENEMIES];
  int n;
  int distance;
  int round;
  int ap;
  int can_flee;
  void (*on_win)(Game *);
  void (*on_flee)(Game *);
  const char *title;
  const char *killer;     /* enemy that landed the killing blow, if any */
  int killer_damage;
} Combat;

typedef struct {
  const char *label;
  const char *dir;
  const char *to_area;
} Exit;

typedef struct {
  const char *label;
  int (*avail)(Game *);
  void (*run)(Game *);
} Action;

typedef struct DialogNode DialogNode;

/* Effect fields are stored as id + 1 so that a zero-initialised option does nothing. */
typedef struct DialogOption {
  const char *label;
  const char *next;
  int (*avail)(Game *);
  int set_flag;      /* 0 none, else FlagId + 1 */
  int give_item;     /* 0 none, else ItemId + 1 */
  int give_qty;      /* 0 means 1 */
  int take_item;     /* 0 none, else ItemId + 1 */
  int xp;
  int caps;
  int advance_quest; /* 0 none, else QuestId + 1 */
  int stage;
  void (*extra)(Game *);
} DialogOption;

#define FLAG_SET(f) ((f) + 1)
#define ITEM_GIVE(i) ((i) + 1)
#define ITEM_TAKE(i) ((i) + 1)
#define QUEST_SET(q) ((q) + 1)

struct DialogNode {
  const char *id;
  const char *text;
  const char *(*dyn)(Game *);
  int flag_on_enter;   /* 0 none, else FlagId + 1 */
  int quest_on_enter;  /* 0 none, else QuestId + 1 */
  int stage_on_enter;
  const DialogOption *options;
  int noptions;
  int end;
};

typedef struct {
  const char *id;
  const char *name;
  const char *(*desc)(Game *);
  const char *(*start)(Game *);
  const DialogNode *nodes;
  int nnodes;
  int (*present)(Game *);
} Npc;

typedef struct {
  const char *id;
  const char *name;
  const char *desc;
  const char *(*dyn_desc)(Game *);
  const Exit *exits;
  int nexits;
  const char *const *npcs;
  int nnpcs;
  const char *const *items;
  int nitems;
  const Action *actions;
  int nactions;
  int worldmap;
} Area;

typedef struct {
  const char *id;
  const char *name;
  int travel_days;
  int danger;
  const char *entry;
  const char *intro;
  const Area *areas;
  int nareas;
  const Npc *const *npcs;
  int nnpcs;
} Location;

typedef struct {
  int item;
  int qty;
} ShopItem;

typedef struct {
  const char *name;
  int faction;      /* RepId whose standing sets prices, or -1 for none */
  int caps;
  ShopItem stock[12];
  int nstock;
  const char *greeting;
} Shop;

typedef struct {
  int joined;
  int dead;
  int hp;
  int max_hp;
} Companion;

typedef struct {
  int loc;
  int area;
  int item;
} DroppedItem;

struct Game {
  Player p;
  int day;
  int hour;
  int water_days;          /* -1 once the chip has been returned */
  int loc;
  int area;
  int mode;
  int discovered[MAX_LOCATIONS];
  unsigned char flags[FLAG_COUNT];
  int quests[QUEST_COUNT];
  int rep[REP_COUNT];
  int karma;
  unsigned int taken[MAX_AREAS];   /* bitmask of ground item slots already picked up */
  unsigned int seen[MAX_AREAS];    /* areas whose opening painting has been shown */
  DroppedItem dropped[MAX_DROPPED];
  int ndropped;
  int pending_perks;
  Companion companions[MAX_COMPANIONS];
  Combat combat;
  int in_combat;
  int game_over;
  int finished;
  int last_ending;
  int last_slot;           /* save slot last written or loaded, 0 for none */
  int difficulty;          /* DIFF_* chosen at character creation */
  int glow_trips;          /* descents into the Glow; the crater gets hotter each time */
};

/* state.c */
const Location *game_location(const Game *g);
const Area *game_area(const Game *g);
int find_location(const char *id);
int find_area(const Location *loc, const char *id);
int area_uid(int loc, int area);
void game_new(Game *g, const char *name, int sex, Special s,
              const int *traits, int ntraits, const int *tags);
void sync_player(Game *g);
int add_item(Game *g, int item, int qty);
int remove_item(Game *g, int item, int qty);
int count_item(const Game *g, int item);
int has_item(const Game *g, int item);
int inv_has_room(const Game *g);
int player_flag(const Game *g, int flag);
void set_flag(Game *g, int flag, int value);
int quest_stage(const Game *g, int quest);
void set_quest(Game *g, int quest, int stage);
void advance_quest(Game *g, int quest, int stage);
void gain_xp(Game *g, int amount);
void heal_player(Game *g, int amount);
void hurt_player(Game *g, int amount);
int reload_weapon(Game *g);
void rest_hours(Game *g, int hours);
void advance_days(Game *g, int days);
int save_game(const Game *g, int slot);
int load_game(Game *g, int slot);
int restart_from_save(Game *g);
int save_summary(int slot, char *out, size_t size);
int slot_dweller(int slot, char *out, size_t size);
int save_exists(int slot);
const char *save_path(int slot);
void log_line(Game *g, const char *text);

/* combat.c */
int combat_start(Game *g, const EnemyDef **defs, int count, int distance,
                 void (*on_win)(Game *));
void combat_run(Game *g);

/* dialogue.c */
void dialogue_run(Game *g, const Npc *npc);

/* shop.c */
void shop_open(Game *g, Shop *shop);

/* content/shops.c */
void shops_init(void);
void shops_restock(void);

/* world.c */
void join_companion(Game *g, int index, int hp);
void game_run(Game *g);
void area_turn(Game *g);
void world_map_turn(Game *g);
void travel_to(Game *g, int loc_index);
void enter_area(Game *g, int loc, int area);
void start_endgame(Game *g);

/* charcreate.c */
int character_create(Game *g);

/* endings.c */
void endings_run(Game *g);

/* content */
extern const Location *LOCATIONS[];
extern int NLOCATIONS_TOTAL;
void content_random_encounter(Game *g, int danger);

#endif
