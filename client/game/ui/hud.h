#ifndef CLIENT_GAME_UI_HUD_H_
#define CLIENT_GAME_UI_HUD_H_

#include <memory>
#include <optional>
#include <string>
#include <vector>

#include <SDL2pp/SDL2pp.hh>

#include "game/player_status.h"
#include "game/ui/border_image.h"
#include "game/ui/text_renderer.h"

/*
    Interfaz que se dibuja sobre la partida: hora, monedas, energia y barra de objetos.
*/
class Hud {
private:
    using CursorPtr = std::unique_ptr<SDL_Cursor, decltype(&SDL_FreeCursor)>;

    struct Label {
        std::string value;
        std::optional<SDL2pp::Texture> texture;
    };

    SDL2pp::Renderer& renderer;
    TextRenderer text;
    BorderImage panel;
    std::vector<SDL2pp::Texture> icons;
    std::vector<SDL2pp::Texture> slot_numbers;
    SDL2pp::Texture menu_icon;
    Label clock;
    Label coins;
    CursorPtr hand_cursor;

    static std::string format_clock(int day, int minutes);

    void set_text(Label& label, const std::string& value);
    void draw_centered(Label& label, int center_x, int y);
    void draw_info(const PlayerStatus& status);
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
