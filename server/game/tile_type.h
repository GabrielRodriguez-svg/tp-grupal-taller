#ifndef __TILE_TYPE_H__
#define __TILE_TYPE_H__

#include <cstdint>

// luego agregar mas tipos de tile
// dependiendo la zona un wall puede ser distinto para el pueblo como para la caverna
// de igual manera se puede modificar en mas tipos

enum class TileType : uint8_t {
    EMPTY,
    SOLID,  // habrá una pared o algo
    SOIL,   // se puede cultivar
    ENEMY_SPAWN,
    PLAYER_SPAWN
};

#endif  // __TILE_TYPE_H__
