#include "game.h"
#include "art.h"
#include "ui.h"

#include <string.h>

static const DialogNode *find_node(const Npc *npc, const char *id) {
  for (int i = 0; i < npc->nnodes; i++)
    if (strcmp(npc->nodes[i].id, id) == 0) return &npc->nodes[i];
  return NULL;
}

void dialogue_run(Game *g, const Npc *npc) {
  if (npc) art_portrait(npc->id);
  const char *node_id = npc->start ? npc->start(g) : "start";
  if (!node_id) node_id = "start";
  int guard = 0;

  while (node_id && guard++ < 200) {
    const DialogNode *node = find_node(npc, node_id);
    if (!node) break;

    if (node->flag_on_enter > 0) set_flag(g, node->flag_on_enter - 1, 1);
    if (node->quest_on_enter > 0)
      advance_quest(g, node->quest_on_enter - 1, node->stage_on_enter);

    ui_blank();
    ui_text(node->dyn ? node->dyn(g) : (node->text ? node->text : "..."));

    if (node->end) break;

    const DialogOption *available[16];
    int count = 0;
    for (int i = 0; i < node->noptions && count < 16; i++) {
      const DialogOption *opt = &node->options[i];
      if (opt->avail && !opt->avail(g)) continue;
      available[count++] = opt;
    }
    if (count == 0) break;

    ui_blank();
    for (int i = 0; i < count; i++) ui_menu_item(i + 1, "%s", available[i]->label);
    ui_menu_item(count + 1, "End conversation.");

    int pick = ui_ask_number("> ", count + 1);
    if (pick <= 0 || pick == count + 1) break;

    const DialogOption *opt = available[pick - 1];

    if (opt->set_flag > 0) set_flag(g, opt->set_flag - 1, 1);
    if (opt->give_item > 0) {
      int item = opt->give_item - 1;
      int qty = opt->give_qty > 0 ? opt->give_qty : 1;
      if (!add_item(g, item, qty)) {
        ui_event("warn", "You have no room for %s.", ITEMS[item].name);
      } else if (qty > 1) {
        ui_event("loot", "You receive %s x%d.", ITEMS[item].name, qty);
      } else {
        ui_event("loot", "You receive %s.", ITEMS[item].name);
      }
    }
    if (opt->take_item > 0) {
      int item = opt->take_item - 1;
      if (!remove_item(g, item, 1))
        ui_event("warn", "You do not have %s.", ITEMS[item].name);
    }
    if (opt->xp > 0) gain_xp(g, opt->xp);
    if (opt->caps != 0) {
      g->p.caps += opt->caps;
      if (g->p.caps < 0) g->p.caps = 0;
      if (opt->caps > 0) ui_event("loot", "You receive %d caps.", opt->caps);
      else ui_event("info", "You pay %d caps.", -opt->caps);
    }
    if (opt->advance_quest > 0)
      advance_quest(g, opt->advance_quest - 1, opt->stage);

    if (opt->extra) {
      opt->extra(g);
      if (g->in_combat || g->finished || g->game_over) return;
    }

    node_id = opt->next;
  }
}
