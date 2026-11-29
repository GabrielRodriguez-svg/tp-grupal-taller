#ifndef CLIENT_GAME_ITEM_ICON_DRAWER_H_
#define CLIENT_GAME_ITEM_ICON_DRAWER_H_

#include <SDL2pp/SDL2pp.hh>

#include "common/protocol/inventory/item_info.h"
#include "game/item_catalog.h"

/*
    Dibuja el ícono de un ítem dentro de un rectángulo.
*/
class ItemIconDrawer {
private:
    ItemCatalog catalog;

public:
    explicit ItemIconDrawer(SDL2pp::Renderer& renderer);

    void draw(SDL2pp::Renderer& renderer, const ItemInfo& item, const SDL2pp::Rect& area);
};

#endif  // CLIENT_GAME_ITEM_ICON_DRAWER_H_
