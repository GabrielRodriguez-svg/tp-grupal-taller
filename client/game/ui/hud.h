#ifndef CLIENT_GAME_UI_HUD_H_
#define CLIENT_GAME_UI_HUD_H_

#include <memory>
#include <optional>
#include <string>
#include <vector>

#include <SDL2pp/SDL2pp.hh>

#include "game/player_status.h"
#include "game/ui/border_image.h"
#include "game/ui/clock_panel.h"
#include "game/ui/text_renderer.h"

/*
    Interfaz que se dibuja sobre la partida: energía, barra de objetos, icono del menú y clock.
*/
class Hud {
private:
    using CursorPtr = std::unique_ptr<SDL_Cursor, decltype(&SDL_FreeCursor)>;

    SDL2pp::Renderer& renderer;
    BorderImage panel;
    std::vector<SDL2pp::Texture> icons;
    std::vector<SDL2pp::Texture> slot_numbers;
    SDL2pp::Texture menu_icon;
    ClockPanel clock;
    CursorPtr hand_cursor;

    void draw_energy(const PlayerStatus& status);
    void draw_hotbar(const PlayerStatus& status);
    void draw_menu_icon();

public:
    explicit Hud(SDL2pp::Renderer& renderer);

    void draw(const PlayerStatus& status);
    bool menu_icon_contains(int x, int y) const;
    void update_cursor(int x, int y);
};

#endif  // CLIENT_GAME_UI_HUD_H_
