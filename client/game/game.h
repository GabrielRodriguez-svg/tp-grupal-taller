#ifndef CLIENT_GAME_GAME_H_
#define CLIENT_GAME_GAME_H_

#include <chrono>
#include <optional>
#include <vector>

#include <SDL2/SDL.h>
#include <SDL2pp/SDL2pp.hh>

#include "game/animated_character.h"
#include "game/direction.h"
#include "lobby/model/appearance.h"
#include "lobby/widgets/character_renderer.h"


class Game {
private:
    using Clock = std::chrono::steady_clock;


    SDL2pp::SDL sdl;
    SDL2pp::Window window;
    SDL2pp::Renderer renderer;
    AnimatedCharacter character;
    bool running;


    std::vector<Direction> held;
    Direction direction;


    int position_x;
    int position_y;


    static std::optional<Direction> to_direction(SDL_Keycode key);


    void handle_events();

    void press(Direction pressed);
    void release(Direction released);


    void refresh_direction();


    void on_direction_changed();


    void update();

    void draw();

    void limit_frame_rate(Clock::time_point& frame_start);

public:
    Game(const CharacterRenderer& character_renderer, const Appearance& appearance);

    void run();

    Game(const Game&) = delete;
    Game& operator=(const Game&) = delete;
};

#endif  // CLIENT_GAME_GAME_H_
