#ifndef CLIENT_GAME_GAME_H_
#define CLIENT_GAME_GAME_H_

#include <chrono>
#include <optional>
#include <vector>

#include <SDL2/SDL.h>
#include <SDL2pp/SDL2pp.hh>

#include "audio/audio_player.h"
#include "game/animated_character.h"
#include "game/direction.h"
#include "game/settings_menu.h"
#include "lobby/model/appearance.h"
#include "lobby/widgets/character_renderer.h"

class Game {
private:
    using Clock = std::chrono::steady_clock;

    SDL2pp::Window window;
    SDL2pp::Renderer renderer;
    AnimatedCharacter character;
    SettingsMenu menu;
    bool running;

    std::vector<Direction> held;
    Direction direction;

    // TODO(server): provisorio, la posición real vendrá del snapshot.
    int position_x;
    int position_y;

    static std::optional<Direction> to_direction(SDL_Keycode key);

    void handle_events();
    void handle_game_event(const SDL_Event& event);
    void handle_menu_action(SettingsMenu::Action action);

    void open_menu();

    void press(Direction pressed);
    void release(Direction released);
    void refresh_direction();

    // TODO(server): mandar MOVE al servidor (connection.send_request) cuando
    // exista el protocolo de juego.
    void on_direction_changed();

    // TODO(server): provisorio, mueve el sprite localmente para probar el input.
    void update();

    void draw();

    void limit_frame_rate(Clock::time_point& frame_start);

public:
    Game(const CharacterRenderer& character_renderer, const Appearance& appearance,
         AudioPlayer& audio);

    void run();

    Game(const Game&) = delete;
    Game& operator=(const Game&) = delete;
};

#endif  // CLIENT_GAME_GAME_H_
