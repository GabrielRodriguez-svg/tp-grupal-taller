#include "game/movement_input.h"

#include <algorithm>

MovementInput::MovementInput(): held(), current(Direction::NONE) {}

bool MovementInput::key_down(SDL_Keycode key) {
    const std::optional<Direction> pressed = to_direction(key);
    if (!pressed) {
        return false;
    }
    forget(*pressed);
    held.push_back(*pressed);
    return refresh();
}

bool MovementInput::key_up(SDL_Keycode key) {
    const std::optional<Direction> released = to_direction(key);
    if (!released) {
        return false;
    }
    forget(*released);
    return refresh();
}

bool MovementInput::release_all() {
    held.clear();
    return refresh();
}

Direction MovementInput::direction() const { return current; }

// private methods

std::optional<Direction> MovementInput::to_direction(SDL_Keycode key) {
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

void MovementInput::forget(Direction direction) {
    held.erase(std::remove(held.begin(), held.end(), direction), held.end());
}

bool MovementInput::refresh() {
    const Direction updated = held.empty() ? Direction::NONE : held.back();
    if (updated == current) {
        return false;
    }
    current = updated;
    return true;
}
