#include "app.h"

App::App():
        sdl(SDL_INIT_VIDEO),
        window(static_cast<std::string>(GAME_NAME), SDL_WINDOWPOS_UNDEFINED,
               SDL_WINDOWPOS_UNDEFINED, SCREEN_WIDTH, SCREEN_HEIGHT, SDL_WINDOW_RESIZABLE),
        renderer(window, -1, SDL_RENDERER_ACCELERATED),
        handler(Socket(static_cast<std::string>(DIRECCION).c_str(),
                       static_cast<std::string>(PUERTO).c_str())) {}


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

        renderer.Clear();
        renderer.Present();
    }
}
