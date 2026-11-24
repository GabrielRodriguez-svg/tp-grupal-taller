#ifndef CLIENT_GAME_GAME_H_
#define CLIENT_GAME_GAME_H_

#include <SDL2/SDL.h>
#include <SDL2pp/SDL2pp.hh>

#include "audio/audio_player.h"
#include "game/animated_character.h"
#include "game/camera.h"
#include "game/frame_limiter.h"
#include "game/game_state.h"
#include "game/movement_input.h"
#include "game/settings_menu.h"
#include "game/tile_loader.h"
#include "game/ui/hud.h"
#include "lobby/model/appearance.h"
#include "lobby/widgets/character_renderer.h"
#include "net/connection.h"

/*
    Corre una partida en una ventana SDL: es dueña de la ventana y del renderer.
*/
class Game {
private:
    SDL2pp::Window window;
    SDL2pp::Renderer renderer;
    Hud hud;
    TileLoader loader;
    AnimatedCharacter character;
    SettingsMenu menu;
    MovementInput movement;
    FrameLimiter frame_limiter;
    Connection& connection;
    GameState state;
    Camera camera;
    bool running;

    void handle_events();
    void handle_game_event(const SDL_Event& event);
    void handle_menu_action(SettingsMenu::Action action);
    void open_menu();
    // TODO(server): mandar MOVE al servidor (connection.send_request) cuando exista el protocolo
    // de juego. Solo se llama cuando la dirección cambia, que es lo que pide el protocolo.
    void on_direction_changed();
    void receive_messages();
    // TODO(server): provisorio, mueve el sprite localmente para probar el input.
    void update();
    void draw();
    void select_slot_from_key(SDL_Keycode key);

public:
    Game(const CharacterRenderer& character_renderer, const Appearance& appearance,
         AudioPlayer& audio, Connection& server_connection);

    void run();

    Game(const Game&) = delete;
    Game& operator=(const Game&) = delete;
};

#endif  // CLIENT_GAME_GAME_H_
