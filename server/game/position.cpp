#include "position.h"

Position::Position(const uint32_t x, const uint32_t y): x(x), y(y) {}


uint32_t Position::get_x() const { return x; }

uint32_t Position::get_y() const { return y; }

bool Position::operator==(const Position& other) const {
    return x == other.get_x() && y == other.get_y();
}

bool Position::operator<(const Position& other) const {
    if (x != other.get_x()) {
        return x < other.get_x();
    }
    return y < other.get_y();
}
