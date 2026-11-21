#ifndef __POSITION_H__
#define __POSITION_H__

#include <cstdint>

class Position {
private:
    float x;
    float y;

public:
    Position(const float x, const float y);

    float get_x() const;

    float get_y() const;

    bool operator==(const Position& other) const;

    bool operator<(const Position& other) const;
};

#endif  // __POSITION_H__
