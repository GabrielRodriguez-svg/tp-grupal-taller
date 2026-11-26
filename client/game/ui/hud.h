#ifndef CLIENT_GAME_UI_HUD_H_
#define CLIENT_GAME_UI_HUD_H_

#include <vector>

#include <SDL2pp/SDL2pp.hh>

#include "game/inventory.h"
#include "game/item_catalog.h"
#include "game/player_status.h"
#include "game/ui/clock_panel.h"
#include "game/ui/text_renderer.h"

/*
    Interfaz que se dibuja sobre la partida: reloj, barras de vida y energía y barra de objetos.
*/
class Hud {
private:
    SDL2pp::Renderer& renderer;
    SDL2pp::Texture hotbar_sprite;
    SDL2pp::Texture bars_sprite;
    ItemCatalog catalog;
    std::vector<SDL2pp::Texture> slot_numbers;
    ClockPanel clock;

    void draw_bar(int column, int src_y, int height, int inner_y, int inner_h, int value,
                  int max_value, int x);
    void draw_bars(const PlayerStatus& status);
    void draw_hotbar(const Inventory& inventory);

public:
    explicit Hud(SDL2pp::Renderer& renderer);

    void draw(const PlayerStatus& status, const Inventory& inventory);
};

#endif  // CLIENT_GAME_UI_HUD_H_
