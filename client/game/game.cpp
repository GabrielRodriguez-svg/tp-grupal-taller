#include "game/game.h"

#include <thread>

#include <SDL2/SDL.h>

#include "window_size.h"

Game::Game():
        sdl(SDL_INIT_VIDEO),
        window("Stardew Valley", SDL_WINDOWPOS_CENTERED, SDL_WINDOWPOS_CENTERED, WINDOW_SIZE,
               WINDOW_SIZE, SDL_WINDOW_SHOWN),
        renderer(window, -1, SDL_RENDERER_ACCELERATED),
        running(true) {}

void Game::handle_events() {
    SDL_Event event;
    while (SDL_PollEvent(&event)) {
        if (event.type == SDL_QUIT ||
            (event.type == SDL_KEYDOWN && event.key.keysym.sym == SDLK_ESCAPE)) {
            running = false;
        }
    }
}

void Game::draw() {
    renderer.SetDrawColor(96, 160, 72, 255);
    renderer.Clear();

    // Placeholder: se reemplaza por el mapa y los jugadores del snapshot.
    renderer.SetDrawColor(240, 200, 60, 255);
    renderer.FillRect(SDL2pp::Rect(WINDOW_SIZE / 2 - 16, WINDOW_SIZE / 2 - 16, 32, 32));

    renderer.Present();
}

void Game::limit_frame_rate(Clock::time_point& frame_start) {
    auto elapsed = Clock::now() - frame_start;
    auto rest = FRAME_DURATION - elapsed;

    if (rest < Clock::duration::zero()) {
        auto behind = -rest;
        auto lost_frames = behind / FRAME_DURATION;
        rest = FRAME_DURATION - (behind % FRAME_DURATION);
        frame_start += lost_frames * FRAME_DURATION;
    }

    std::this_thread::sleep_for(rest);
    frame_start += FRAME_DURATION;
}

void Game::run() {
    auto frame_start = Clock::now();
    while (running) {
        handle_events();
        draw();
        limit_frame_rate(frame_start);
    }
}
