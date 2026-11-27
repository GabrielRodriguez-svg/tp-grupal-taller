#include "position.h"

Position::Position(const float x, const float y): x(x), y(y) {}


float Position::get_x() const { return x; }

float Position::get_y() const { return y; }

bool Position::operator==(const Position& other) const {
    return x == other.get_x() && y == other.get_y();
}

bool Position::operator<(const Position& other) const {
    if (x != other.get_x()) {
        return x < other.get_x();
    }
    return y < other.get_y();
}
