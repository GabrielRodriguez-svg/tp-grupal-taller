#ifndef __POSITION_H__
#define __POSITION_H__

#include <cstdint>

class Position {
private:
    const uint32_t x;
    const uint32_t y;

public:
    Position(const uint32_t x, const uint32_t y);

    uint32_t get_x() const;

    uint32_t get_y() const;

    bool operator==(const Position& other) const;

    bool operator<(const Position& other) const;
};

#endif  // __POSITION_H__
