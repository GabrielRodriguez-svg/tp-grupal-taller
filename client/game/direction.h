#ifndef CLIENT_GAME_DIRECTION_H_
#define CLIENT_GAME_DIRECTION_H_

#include <cstdint>

// TODO : mover a common/ cuando se definan los tipos del protocolo de juego
enum class Direction : uint8_t { NONE = 0x00, UP = 0x01, DOWN = 0x02, LEFT = 0x03, RIGHT = 0x04 };

#endif  // CLIENT_GAME_DIRECTION_H_
