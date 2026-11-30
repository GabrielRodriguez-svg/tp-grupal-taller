#ifndef CLIENT_GAME_SLOT_GRID_H_
#define CLIENT_GAME_SLOT_GRID_H_

#include <vector>

#include <SDL2pp/SDL2pp.hh>

#include "common/protocol/inventory/item_info.h"
#include "game/item_catalog.h"
#include "game/slot_layout.h"

/*
    Dibuja el contenido de un slot (fondo, ícono y cantidad) dentro de una SlotLayout. Concentra
    el catálogo de íconos y los números para que las dos grillas de la ventana del cofre los
    compartan.
*/
class SlotGrid {
private:
    SDL2pp::Renderer& renderer;
    ItemCatalog catalog;
    std::vector<SDL2pp::Texture> amounts;

    void fill(SDL_Color color, const SDL2pp::Rect& area);
    void draw_icon(const ItemInfo& item, const SDL2pp::Rect& cell);
    void draw_amount(uint8_t amount, const SDL2pp::Rect& cell);

public:
    explicit SlotGrid(SDL2pp::Renderer& renderer);

    void draw_slot(const SlotLayout& layout, int index, const SlotInfo& slot, bool hovered);

    SlotGrid(const SlotGrid&) = delete;
    SlotGrid& operator=(const SlotGrid&) = delete;
};

#endif  // CLIENT_GAME_SLOT_GRID_H_
