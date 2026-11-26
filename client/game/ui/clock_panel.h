#ifndef CLIENT_GAME_UI_CLOCK_PANEL_H_
#define CLIENT_GAME_UI_CLOCK_PANEL_H_

#include <cstdint>
#include <optional>
#include <string>
#include <vector>

#include <SDL2pp/SDL2pp.hh>

#include "game/player_status.h"
#include "game/ui/text_renderer.h"

/*
    Reloj del juego: muestra el día, la hora y las monedas.
*/
class ClockPanel {
private:
    SDL2pp::Renderer& renderer;
    SDL2pp::Texture sheet;
    TextRenderer text;
    std::vector<SDL2pp::Texture> digits;
    std::optional<SDL2pp::Texture> day_text;
    std::optional<SDL2pp::Texture> time_text;
    std::string shown_day;
    std::string shown_time;

    static SDL2pp::Rect place(int x, int y, int w, int h);
    static std::string time_of(int minutes);
    void refresh(std::optional<SDL2pp::Texture>& texture, std::string& shown,
                 const std::string& value);
    void draw_centered(SDL2pp::Texture& texture, const SDL2pp::Rect& area);
    void draw_hand(int minutes);
    void draw_coins(uint32_t coins);

public:
    explicit ClockPanel(SDL2pp::Renderer& renderer);

    void draw(const PlayerStatus& status);

    ClockPanel(const ClockPanel&) = delete;
    ClockPanel& operator=(const ClockPanel&) = delete;
};

#endif  // CLIENT_GAME_UI_CLOCK_PANEL_H_
