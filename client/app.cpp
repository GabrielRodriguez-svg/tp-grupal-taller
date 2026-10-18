#include "app.h"

#include <string>

#include <SDL2/SDL.h>
#include <SDL2/SDL_events.h>
#include <SDL2/SDL_keycode.h>
#include <SDL2pp/Color.hh>
#include <SDL2pp/SDL.hh>


App::App():
        sdl(SDL_INIT_VIDEO),
        window(static_cast<std::string>(GAME_NAME), SDL_WINDOWPOS_UNDEFINED,
               SDL_WINDOWPOS_UNDEFINED, SCREEN_WIDTH, SCREEN_HEIGHT, SDL_WINDOW_RESIZABLE),
        renderer(window, -1, SDL_RENDERER_ACCELERATED) {}


void App::run() {
    bool quit = false;
    SDL_Event e;

    renderer.Clear();
    renderer.Present();

    while (!quit) {
        while (SDL_PollEvent(&e) != 0) {
            if (e.type == SDL_QUIT) {
                quit = true;
            }
        }

        // si la accion es unirse a una partida es cuando recien se crean
        // auto handler = new ClientHandler(direccion_de_conexion)

        renderer.Clear();
        renderer.Present();
    }
}
