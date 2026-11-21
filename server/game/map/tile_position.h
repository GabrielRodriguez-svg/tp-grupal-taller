#ifndef __TILE_POSITION_H__
#define __TILE_POSITION_H__

#include <cstdint>

class TilePosition {
private:
    const uint16_t x;
    const uint16_t y;

public:
    TilePosition(const uint16_t& x, const uint16_t& y);

    uint16_t get_x() const;

    uint16_t get_y() const;

    bool operator==(const TilePosition& other) const;

    bool operator<(const TilePosition& other) const;
};

#endif  // __TILE_POSITION_H__
