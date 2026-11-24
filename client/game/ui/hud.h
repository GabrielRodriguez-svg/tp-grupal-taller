#ifndef CLIENT_GAME_UI_HUD_H_
#define CLIENT_GAME_UI_HUD_H_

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
    struct Label {
        std::string value;
        std::optional<SDL2pp::Texture> texture;
    };

    SDL2pp::Renderer& renderer;
    TextRenderer text;
    BorderImage panel;
    std::vector<SDL2pp::Texture> icons;
    Label clock;
    Label coins;

    static std::string format_clock(int day, int minutes);

    void set_text(Label& label, const std::string& value);
    void draw_centered(Label& label, int center_x, int y);
    void draw_info(const PlayerStatus& status);
    void draw_energy(const PlayerStatus& status);
    void draw_hotbar(const PlayerStatus& status);

public:
    explicit Hud(SDL2pp::Renderer& renderer);

    void draw(const PlayerStatus& status);
};

#endif  // CLIENT_GAME_UI_HUD_H_
