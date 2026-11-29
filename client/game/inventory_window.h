#ifndef CLIENT_GAME_INVENTORY_WINDOW_H_
#define CLIENT_GAME_INVENTORY_WINDOW_H_

#include <memory>
#include <optional>
#include <vector>

#include <SDL2/SDL.h>
#include <SDL2pp/SDL2pp.hh>

#include "common/protocol/game/client_to_server/swap_slots.h"
#include "game/inventory.h"
#include "game/item_catalog.h"
#include "game/ui/border_image.h"

/*
    Ventana con todos los slot_total del inventario. Permite intercambiar dos slot_total con dos
   clics
*/
class InventoryWindow {
private:
    using CursorPtr = std::unique_ptr<SDL_Cursor, decltype(&SDL_FreeCursor)>;

    SDL2pp::Renderer& renderer;
    ItemCatalog catalog;
    SDL2pp::Texture hotbar_sprite;
    SDL2pp::Texture slots_sprite;
    BorderImage title_frame;
    SDL2pp::Texture title;
    std::vector<SDL2pp::Texture> amounts;
    CursorPtr hand_cursor;
    bool opened;
    std::optional<int> picked;
    std::optional<int> hovered;

    static int visible_slots(const Inventory& inventory);
    static int columns_for(int slot_total);
    static SDL2pp::Rect sprite_rect(int slot_total);
    static SDL2pp::Rect slot_rect(int index, int slot_total);
    static std::optional<int> slot_at(int x, int y, int slot_total);

    void fill(SDL_Color color, const SDL2pp::Rect& area);
    void draw_border(SDL_Color color, const SDL2pp::Rect& cell, int thickness);
    void draw_title(int sprite_y);
    void draw_slot(int index, const Inventory& inventory, int slot_total);
    void draw_icon(const ItemInfo& item, const SDL2pp::Rect& cell);
    void draw_amount(uint8_t amount, const SDL2pp::Rect& cell);
    void update_hover(int x, int y, int slot_total);
    std::optional<SwapSlotsDTO> press(int x, int y, const Inventory& inventory);

public:
    explicit InventoryWindow(SDL2pp::Renderer& renderer);

    void open();
    void close();
    bool is_open() const;
    std::optional<SwapSlotsDTO> handle_event(const SDL_Event& event, const Inventory& inventory);
    void draw(const Inventory& inventory);

    InventoryWindow(const InventoryWindow&) = delete;
    InventoryWindow& operator=(const InventoryWindow&) = delete;
};

#endif  // CLIENT_GAME_INVENTORY_WINDOW_H_
