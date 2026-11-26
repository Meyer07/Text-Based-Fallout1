#include "game.h"
#include "ui.h"

#include <stdio.h>

/* A faction that likes you shaves the price; one that hates you adds to it. */
static int rep_discount(const Game *g, const Shop *shop) {
  if (shop->faction < 0 || shop->faction >= REP_COUNT) return 0;
  int rep = rep_value(g, shop->faction);
  if (rep >= 75) return 20;
  if (rep >= 40) return 10;
  if (rep <= -75) return -30;
  if (rep <= -40) return -15;
  return 0;
}

static int buy_price(const Game *g, const Shop *shop, int value) {
  int barter = skill_value(&g->p, SK_BARTER);
  int price = value * (175 - barter / 2) / 100;
  price = price * (100 - rep_discount(g, shop)) / 100;
  return price < 1 ? 1 : price;
}

static int sell_price(const Game *g, const Shop *shop, int value) {
  int barter = skill_value(&g->p, SK_BARTER);
  int price = value * (40 + barter / 2) / 100;
  price = price * (100 + rep_discount(g, shop)) / 100;
  return price < 1 ? 1 : price;
}

static void shop_buy(Game *g, Shop *shop) {
  for (;;) {
    ui_blank();
    int shown = 0;
    int index[12];
    for (int i = 0; i < shop->nstock; i++) {
      if (shop->stock[i].qty <= 0) continue;
      index[shown] = i;
      ui_menu_item(shown + 1, "%-22s %4d caps  (stock %d)",
                   ITEMS[shop->stock[i].item].name,
                   buy_price(g, shop, ITEMS[shop->stock[i].item].value),
                   shop->stock[i].qty);
      shown++;
    }
    if (shown == 0) {
      ui_event("info", "There is nothing left to buy.");
      return;
    }
    ui_menu_item(shown + 1, "Back");

    int pick = ui_ask_number("Buy which? ", shown + 1);
    if (pick <= 0 || pick == shown + 1) return;

    ShopItem *entry = &shop->stock[index[pick - 1]];
    const ItemDef *def = &ITEMS[entry->item];
    int price = buy_price(g, shop, def->value);

    if (g->p.caps < price) {
      ui_event("warn", "You cannot afford that.");
      continue;
    }
    if (!item_is_stackable(entry->item) && !inv_has_room(g)) {
      ui_event("warn", "You have no room for that.");
      continue;
    }
    if (!add_item(g, entry->item, 1)) {
      ui_event("warn", "You have no room for that.");
      continue;
    }
    g->p.caps -= price;
    shop->caps += price;
    entry->qty--;
    ui_event("good", "You buy the %s for %d caps.", def->name, price);
  }
}

static void shop_sell(Game *g, Shop *shop) {
  for (;;) {
    ui_blank();
    int shown = 0;
    int slot[64];
    for (int i = 0; i < g->p.ninv && shown < 64; i++) {
      int item = g->p.inv[i].item;
      if (ITEMS[item].type == IT_QUEST) continue;
      if (i == g->p.weapon || i == g->p.armor) continue;
      if (g->p.weapon == item || g->p.armor == item) continue;
      slot[shown] = i;
      int price = sell_price(g, shop, ITEMS[item].value);
      ui_menu_item(shown + 1, "%-22s %4d caps  (you have %d)",
                   ITEMS[item].name, price, g->p.inv[i].qty);
      shown++;
    }
    if (shown == 0) {
      ui_event("info", "You have nothing to sell.");
      return;
    }
    ui_menu_item(shown + 1, "Back");

    int pick = ui_ask_number("Sell which? ", shown + 1);
    if (pick <= 0 || pick == shown + 1) return;

    int slot_index = slot[pick - 1];
    int item = g->p.inv[slot_index].item;
    int price = sell_price(g, shop, ITEMS[item].value);
    if (shop->caps < price) {
      ui_event("warn", "%s cannot afford that.", shop->name);
      continue;
    }

    int merged = 0;
    for (int i = 0; i < shop->nstock; i++) {
      if (shop->stock[i].item == item && item_is_stackable(item)) {
        shop->stock[i].qty++;
        merged = 1;
        break;
      }
    }
    if (!merged) {
      if (shop->nstock >= 12) {
        ui_event("warn", "%s has no room for that.", shop->name);
        continue;
      }
      shop->stock[shop->nstock].item = item;
      shop->stock[shop->nstock].qty = 1;
      shop->nstock++;
    }

    remove_item(g, item, 1);
    g->p.caps += price;
    shop->caps -= price;
    ui_event("good", "You sell the %s for %d caps.", ITEMS[item].name, price);
  }
}

void shop_open(Game *g, Shop *shop) {
  ui_heading("%s", shop->name);
  if (shop->greeting) ui_text(shop->greeting);
  ui_say("The merchant has %d caps.", shop->caps);

  for (;;) {
    ui_blank();
    ui_menu_item(1, "Buy");
    ui_menu_item(2, "Sell");
    ui_menu_item(3, "Leave");
    int pick = ui_ask_number("> ", 3);
    if (pick <= 0 || pick == 3) return;
    if (pick == 1) shop_buy(g, shop);
    else shop_sell(g, shop);
  }
}
