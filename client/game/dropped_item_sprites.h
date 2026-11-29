#ifndef CLIENT_GAME_DROPPED_ITEM_SPRITES_H_
#define CLIENT_GAME_DROPPED_ITEM_SPRITES_H_

#include <SDL2pp/SDL2pp.hh>

#include "common/protocol/inventory/item_info.h"
#include "game/item_catalog.h"

/*
    Dibuja los ítems tirados en el piso con el mismo ícono que tienen en el inventario,
    pero más chico.
*/
class DroppedItemSprites {
private:
    ItemCatalog catalog;

public:
    explicit DroppedItemSprites(SDL2pp::Renderer& renderer);

    void draw(SDL2pp::Renderer& renderer, const SlotInfo& slot, int x, int y);
};

#endif  // CLIENT_GAME_DROPPED_ITEM_SPRITES_H_
