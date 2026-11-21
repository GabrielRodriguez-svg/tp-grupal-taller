#ifndef CLIENT_GAME_MOVEMENT_INPUT_H_
#define CLIENT_GAME_MOVEMENT_INPUT_H_

#include <optional>
#include <vector>

#include <SDL2/SDL.h>

#include "common/protocol/game/direction.h"

/*
    Traduce las teclas de movimiento apretadas en la dirección que quiere el jugador: gana la
   última que se apretó.
*/
class MovementInput {
private:
    std::vector<Direction> held;
    Direction current;

    static std::optional<Direction> to_direction(SDL_Keycode key);
    void forget(Direction direction);
    bool refresh();

public:
    MovementInput();

    bool key_down(SDL_Keycode key);
    bool key_up(SDL_Keycode key);
    bool release_all();
    Direction direction() const;
};

#endif  // CLIENT_GAME_MOVEMENT_INPUT_H_
