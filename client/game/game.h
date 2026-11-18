#ifndef CLIENT_GAME_GAME_H_
#define CLIENT_GAME_GAME_H_

#include <QPixmap>
#include <chrono>

#include <SDL2pp/SDL2pp.hh>

#include "lobby/model/appearance.h"
#include "lobby/widgets/character_renderer.h"

class Game {
private:
    using Clock = std::chrono::steady_clock;

    SDL2pp::SDL sdl;
    SDL2pp::Window window;
    SDL2pp::Renderer renderer;
    SDL2pp::Texture character;
    bool running;

    static SDL2pp::Texture make_texture(SDL2pp::Renderer& renderer, const QPixmap& pixmap);

    void handle_events();

    void draw();

    void limit_frame_rate(Clock::time_point& frame_start);

public:
    Game(const CharacterRenderer& character_renderer, const Appearance& appearance);

    void run();

    Game(const Game&) = delete;
    Game& operator=(const Game&) = delete;
};

#endif  // CLIENT_GAME_GAME_H_
