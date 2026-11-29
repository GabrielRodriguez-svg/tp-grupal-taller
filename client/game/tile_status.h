#ifndef CLIENT_TILE_STATUS_H_
#define CLIENT_TILE_STATUS_H_

#include <cstdint>

#include "common/map/tile_flags.h"

/*
    Lee el byte de flags de un tile. Existe para que el dibujo no tenga que operar con bits: las
   máscaras salen del enum TileFlags que comparte con el servidor.
*/
class TileStatus {
private:
    uint8_t value;

    bool has(TileFlags flag) const;

public:
    explicit TileStatus(uint8_t value);

    bool any() const;
    bool tilled() const;
    bool watered() const;
    bool needs_water() const;
    bool ready_to_harvest() const;
};

#endif  // CLIENT_TILE_STATUS_H_
