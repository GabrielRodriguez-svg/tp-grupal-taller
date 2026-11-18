#ifndef CLIENT_GAME_GAME_H_
#define CLIENT_GAME_GAME_H_

#include <chrono>

#include <SDL2pp/SDL2pp.hh>

class Game {
private:
    using Clock = std::chrono::steady_clock;

    static constexpr int FPS = 60;
    static constexpr std::chrono::nanoseconds FRAME_DURATION =
            std::chrono::nanoseconds(std::chrono::seconds(1)) / FPS;

    SDL2pp::SDL sdl;
    SDL2pp::Window window;
    SDL2pp::Renderer renderer;
    bool running;

    void handle_events();

    void draw();

    void limit_frame_rate(Clock::time_point& frame_start);

public:
    Game();

    void run();

    Game(const Game&) = delete;
    Game& operator=(const Game&) = delete;
};

#endif  // CLIENT_GAME_GAME_H_
