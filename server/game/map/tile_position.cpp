#include "tile_position.h"

#include <cstdint>

TilePosition::TilePosition(const uint16_t& x, const uint16_t& y): x(x), y(y) {}


uint16_t TilePosition::get_x() const { return x; }

uint16_t TilePosition::get_y() const { return y; }

bool TilePosition::operator==(const TilePosition& other) const {
    return x == other.get_x() && y == other.get_y();
}

bool TilePosition::operator<(const TilePosition& other) const {
    if (x != other.get_x()) {
        return x < other.get_x();
    }
    return y < other.get_y();
}
