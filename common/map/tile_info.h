#ifndef __TILE_INFO_H__
#define __TILE_INFO_H__

#include <cstdint>

#include "content_type.h"
#include "tile_type.h"

// información dinamica del tile del mapa que sí se modifica (el map no es constante)
struct TileRuntimeInfo {
    uint16_t x_tile_position;
    uint16_t y_tile_position;
    ContentType type;
    uint8_t sub_type;
    bool is_tilled;
    uint8_t grow_state;  // 0 = no aplica --> a partir de 1 en adelante son las faces de crecimiento
                         // cada planta tiene 5 fases (solo una tiene 6)
};

// información estática del tile mapa que no se modifica (el map es constante)
struct TileMapInfo {
    uint16_t x_tile_position;
    uint16_t y_tile_position;
    TileType type;
};

#endif  // __TILE_INFO_H__
