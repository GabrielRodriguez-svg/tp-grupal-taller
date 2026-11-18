#include "game/game.h"

#include <QImage>
#include <thread>

#include <SDL2/SDL.h>

#include "window_size.h"

namespace {
constexpr int FPS = 60;
constexpr std::chrono::nanoseconds FRAME_DURATION =
        std::chrono::nanoseconds(std::chrono::seconds(1)) / FPS;
constexpr int CHARACTER_SCALE = 3;
}  // namespace

Game::Game(const CharacterRenderer& character_renderer, const Appearance& appearance):
        sdl(SDL_INIT_VIDEO),
        window("Stardew Valley", SDL_WINDOWPOS_CENTERED, SDL_WINDOWPOS_CENTERED, WINDOW_SIZE,
               WINDOW_SIZE, SDL_WINDOW_SHOWN),
        renderer(window, -1, SDL_RENDERER_ACCELERATED),
        character(make_texture(renderer, character_renderer.render(appearance))),
        running(true) {}

SDL2pp::Texture Game::make_texture(SDL2pp::Renderer& renderer, const QPixmap& pixmap) {
    const QImage image = pixmap.toImage().convertToFormat(QImage::Format_RGBA8888);

    SDL2pp::Texture texture(renderer, SDL_PIXELFORMAT_RGBA32, SDL_TEXTUREACCESS_STATIC,
                            image.width(), image.height());
    texture.Update(SDL2pp::NullOpt, image.constBits(), static_cast<int>(image.bytesPerLine()));
    texture.SetBlendMode(SDL_BLENDMODE_BLEND);
    return texture;
}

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
    const int width = character.GetWidth() * CHARACTER_SCALE;
    const int height = character.GetHeight() * CHARACTER_SCALE;
    renderer.Copy(
            character, SDL2pp::NullOpt,
            SDL2pp::Rect((WINDOW_SIZE - width) / 2, (WINDOW_SIZE - height) / 2, width, height));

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
