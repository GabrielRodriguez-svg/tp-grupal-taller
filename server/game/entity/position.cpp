#include "position.h"

#include <algorithm>
#include <cmath>
#include <cstdint>

Position::Position(const float x, const float y): x(x), y(y) {}


float Position::get_x() const { return x; }

float Position::get_y() const { return y; }

uint16_t Position::get_x_tile() const {
    return static_cast<uint16_t>(std::max(0.0f, std::floor(get_x())));
}

uint16_t Position::get_y_tile() const {
    return static_cast<uint16_t>(std::max(0.0f, std::floor(get_y())));
}

bool Position::operator==(const Position& other) const {
    return x == other.get_x() && y == other.get_y();
}

bool Position::operator<(const Position& other) const {
    if (x != other.get_x()) {
        return x < other.get_x();
    }
    return y < other.get_y();
}
