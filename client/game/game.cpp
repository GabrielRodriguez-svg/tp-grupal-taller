#include "game/game.h"

#include <algorithm>

#include "window_size.h"

namespace {
constexpr int CHARACTER_SCALE = 3;
constexpr int MOVE_SPEED = 4;
}  // namespace

Game::Game(const CharacterRenderer& character_renderer, const Appearance& appearance,
           AudioPlayer& audio):
        window("Stardew Valley", SDL_WINDOWPOS_CENTERED, SDL_WINDOWPOS_CENTERED, WINDOW_SIZE,
               WINDOW_SIZE, SDL_WINDOW_SHOWN),
        renderer(window, -1, SDL_RENDERER_ACCELERATED),
        character(renderer, character_renderer.render_sheet(appearance)),
        menu(renderer, audio),
        movement(),
        frame_limiter(),
        running(true),
        position_x(WINDOW_SIZE / 2),
        position_y(WINDOW_SIZE / 2) {}

void Game::run() {
    while (running) {
        handle_events();
        update();
        draw();
        frame_limiter.wait();
    }
}

// private methods

void Game::handle_events() {
    SDL_Event event;
    while (SDL_PollEvent(&event)) {
        if (event.type == SDL_QUIT) {
            running = false;
        } else if (menu.is_open()) {
            handle_menu_action(menu.handle_event(event));
        } else {
            handle_game_event(event);
        }
    }
}

void Game::handle_game_event(const SDL_Event& event) {
    switch (event.type) {
        case SDL_KEYDOWN:
            if (event.key.keysym.sym == SDLK_ESCAPE) {
                open_menu();
            } else if (event.key.repeat == 0 && movement.key_down(event.key.keysym.sym)) {
                on_direction_changed();
            }
            break;
        case SDL_KEYUP:
            if (movement.key_up(event.key.keysym.sym)) {
                on_direction_changed();
            }
            break;
        case SDL_WINDOWEVENT:
            if (event.window.event == SDL_WINDOWEVENT_FOCUS_LOST && movement.release_all()) {
                on_direction_changed();
            }
            break;
        default:
            break;
    }
}

void Game::handle_menu_action(SettingsMenu::Action action) {
    switch (action) {
        case SettingsMenu::Action::RESUME:
            menu.close();
            break;
        case SettingsMenu::Action::LEAVE_GAME:
            running = false;
            break;
        case SettingsMenu::Action::REQUEST_MULTIPLAYER_CODE:
            // TODO(server): connection.send_request(REQUEST_MULTIPLAYER_CODE) y mostrar
            // el código que responda el servidor (MULTIPLAYER_CODE).
            break;
        case SettingsMenu::Action::NONE:
            break;
    }
}

void Game::open_menu() {
    if (movement.release_all()) {
        on_direction_changed();
    }
    menu.open();
}

void Game::on_direction_changed() {
    // TODO(server): connection.send_request(MOVE, movement.direction()).
    character.set_direction(movement.direction());
}

void Game::update() {
    switch (movement.direction()) {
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

    if (menu.is_open()) {
        menu.draw();
    }

    renderer.Present();
}
