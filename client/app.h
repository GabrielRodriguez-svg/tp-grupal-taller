#ifndef __APP_H__
#define __APP_H__

#include <SDL2pp/Renderer.hh>
#include <SDL2pp/SDL.hh>
#include <SDL2pp/Window.hh>

#include "../common/constants.h"
#include "../common/queue.h"

#include "receiver.h"
#include "sender.h"

class App {
private:
    SDL2pp::SDL sdl;  // init() of SDL
    SDL2pp::Window window;
    SDL2pp::Renderer renderer;

public:
    App();

    void run();

    ~App() = default;
};

#endif  // __JUEGO_APP_H__
