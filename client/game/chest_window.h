#ifndef CLIENT_GAME_CHEST_WINDOW_H_
#define CLIENT_GAME_CHEST_WINDOW_H_

#include <memory>
#include <optional>

#include <SDL2/SDL.h>
#include <SDL2pp/SDL2pp.hh>

#include "common/protocol/game/client_to_server/chest_transfer.h"
#include "common/protocol/game/server_to_client/chest_content.h"
#include "game/inventory.h"
#include "game/slot_grid.h"
#include "game/slot_layout.h"
#include "game/ui/border_image.h"

/*
    Ventana del cofre: muestra el contenido del cofre y el inventario del jugador, y convierte
    un clic en una transferencia (clic izquierdo: toda la pila, derecho: una unidad).
*/
class ChestWindow {
private:
    using CursorPtr = std::unique_ptr<SDL_Cursor, decltype(&SDL_FreeCursor)>;

    struct SlotRef {
        bool in_chest;
        int index;
    };

    struct Layouts {
        SlotLayout chest;
        SlotLayout inventory;
    };

    SDL2pp::Renderer& renderer;
    SlotGrid slot_grid;
    BorderImage frame;
    SDL2pp::Texture chest_label;
    SDL2pp::Texture inventory_label;
    CursorPtr hand_cursor;
    bool opened;
    std::optional<SlotRef> hovered;

    static int columns_for(int slot_count);
    static Layouts layouts(const Inventory& inventory, const ChestContentDTO& chest);
    static std::optional<SlotRef> slot_under(int x, int y, const Layouts& placed);

    bool is_hovered(bool in_chest, int index) const;
    void draw_label(SDL2pp::Texture& label, const SDL2pp::Rect& panel);
    void update_hover(int x, int y, const Layouts& placed);
    std::optional<ChestTransferDTO> press(const SDL_MouseButtonEvent& click,
                                          const Inventory& inventory, const ChestContentDTO& chest);

public:
    explicit ChestWindow(SDL2pp::Renderer& renderer);

    void open();
    void close();
    bool is_open() const;
    std::optional<ChestTransferDTO> handle_event(const SDL_Event& event, const Inventory& inventory,
                                                 const ChestContentDTO& chest);
    void draw(const Inventory& inventory, const ChestContentDTO& chest);

    ChestWindow(const ChestWindow&) = delete;
    ChestWindow& operator=(const ChestWindow&) = delete;
};

#endif  // CLIENT_GAME_CHEST_WINDOW_H_
