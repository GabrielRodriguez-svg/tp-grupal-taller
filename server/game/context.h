#ifndef __CONTEXT_H__
#define __CONTEXT_H__

#include <string>

#include "map/tile.h"
#include "map/zone.h"

struct Context {
    const std::string& player;  // el jugador que lo realizó
    Tile& tile_target;          // el tile objetivo a realizar la accion con el item
    Zone& zone_target;          // la zona en la que se requiere hacer la acción

    Context(const std::string& player, Tile& tile, Zone& zone):
            player(player), tile_target(tile), zone_target(zone) {}
};

#endif  // __CONTEXT_H__
