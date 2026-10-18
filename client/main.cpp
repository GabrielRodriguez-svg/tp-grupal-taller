
#include <cstdlib>
#include <exception>
#include <iostream>

#include <SDL2/SDL.h>
#include <SDL2/SDL_events.h>
#include <SDL2pp/SDL2pp.hh>

#include "app.h"

int main() try {

    App app;
    app.run();

    // Here all resources are automatically released and library deinitialized
    return EXIT_SUCCESS;
} catch (const std::exception& e) {
    std::cerr << e.what() << std::endl;
    return EXIT_FAILURE;
} catch (...) {}
