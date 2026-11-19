#include "game/game.h"

#include <algorithm>
#include <thread>

#include "window_size.h"

namespace {
constexpr int FPS = 60;
constexpr std::chrono::nanoseconds FRAME_DURATION =
        std::chrono::nanoseconds(std::chrono::seconds(1)) / FPS;
constexpr int CHARACTER_SCALE = 3;
constexpr int MOVE_SPEED = 4;
}  // namespace

Game::Game(const CharacterRenderer& character_renderer, const Appearance& appearance):
        sdl(SDL_INIT_VIDEO),
        window("Stardew Valley", SDL_WINDOWPOS_CENTERED, SDL_WINDOWPOS_CENTERED, WINDOW_SIZE,
               WINDOW_SIZE, SDL_WINDOW_SHOWN),
        renderer(window, -1, SDL_RENDERER_ACCELERATED),
        character(renderer, character_renderer.render_sheet(appearance)),
        running(true),
        held(),
        direction(Direction::NONE),
        position_x(WINDOW_SIZE / 2),
        position_y(WINDOW_SIZE / 2) {}

std::optional<Direction> Game::to_direction(SDL_Keycode key) {
    switch (key) {
        case SDLK_w:
        case SDLK_UP:
            return Direction::UP;
        case SDLK_s:
        case SDLK_DOWN:
            return Direction::DOWN;
        case SDLK_a:
        case SDLK_LEFT:
            return Direction::LEFT;
        case SDLK_d:
        case SDLK_RIGHT:
            return Direction::RIGHT;
        default:
            return std::nullopt;
    }
}

void Game::handle_events() {
    SDL_Event event;
    while (SDL_PollEvent(&event)) {
        switch (event.type) {
            case SDL_QUIT:
                running = false;
                break;
            case SDL_KEYDOWN:
                if (event.key.keysym.sym == SDLK_ESCAPE) {
                    running = false;
                } else if (event.key.repeat == 0) {  // ignoramos el autorepeat del teclado
                    if (auto pressed = to_direction(event.key.keysym.sym)) {
                        press(*pressed);
                    }
                }
                break;
            case SDL_KEYUP:
                if (auto released = to_direction(event.key.keysym.sym)) {
                    release(*released);
                }
                break;
            case SDL_WINDOWEVENT:
                if (event.window.event == SDL_WINDOWEVENT_FOCUS_LOST) {
                    held.clear();
                    refresh_direction();
                }
                break;
            default:
                break;
        }
    }
}

void Game::press(Direction pressed) {
    release(pressed);
    held.push_back(pressed);
    refresh_direction();
}

void Game::release(Direction released) {
    held.erase(std::remove(held.begin(), held.end(), released), held.end());
    refresh_direction();
}

void Game::refresh_direction() {
    const Direction current = held.empty() ? Direction::NONE : held.back();
    if (current != direction) {
        direction = current;
        on_direction_changed();
    }
}

void Game::on_direction_changed() { character.set_direction(direction); }

void Game::update() {
    switch (direction) {
        case Direction::UP:
            position_y -= MOVE_SPEED;
            break;
        case Direction::DOWN:
            position_y += MOVE_SPEED;
            break;
        case Direction::LEFT:
            position_x -= MOVE_SPEED;
            break;
        case Direction::RIGHT:
            position_x += MOVE_SPEED;
            break;
        case Direction::NONE:
            break;
    }
    position_x = std::clamp(position_x, 0, WINDOW_SIZE);
    position_y = std::clamp(position_y, 0, WINDOW_SIZE);
}

void Game::draw() {
    renderer.SetDrawColor(96, 160, 72, 255);
    renderer.Clear();

    character.draw(renderer, position_x, position_y, CHARACTER_SCALE);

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
        update();
        draw();
        limit_frame_rate(frame_start);
    }
}
