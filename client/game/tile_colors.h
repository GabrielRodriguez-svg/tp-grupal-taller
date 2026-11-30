#ifndef CLIENT_GAME_TILE_COLORS_H_
#define CLIENT_GAME_TILE_COLORS_H_

#include <SDL2/SDL.h>

#include "common/map/tile_type.h"

/*
    Color plano de cada tipo de tile y qué tipos no se pintan. Lo comparten el mapa del juego y la
    miniatura del libro del mundo, para que los dos usen la misma tabla.
*/
class TileColors {
public:
    static bool is_painted(TileType type);
    static SDL_Color of(TileType type);
};

#endif  // CLIENT_GAME_TILE_COLORS_H_
