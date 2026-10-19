#ifndef __APP_H__
#define __APP_H__

#include <string>

#include <SDL2/SDL.h>
#include <SDL2/SDL_events.h>
#include <SDL2/SDL_keycode.h>
#include <SDL2pp/Color.hh>
#include <SDL2pp/Renderer.hh>
#include <SDL2pp/SDL.hh>
#include <SDL2pp/Window.hh>

#include "../common/constants.h"
#include "../common/queue.h"
#include "../common/socket.h"

#include "client_handler.h"
#include "receiver.h"
#include "sender.h"

class App {
private:
    SDL2pp::SDL sdl;  // init() of SDL
    SDL2pp::Window window;
    SDL2pp::Renderer renderer;
    ClientHandler handler;

public:
    App();

    void run();

    ~App() = default;
};

#endif  // __JUEGO_APP_H__
