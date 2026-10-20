#include "casilla.h"

Casilla::Casilla(const uint16_t x, const uint16_t y): x(x), y(y) {}

uint16_t Casilla::get_x() const { return x; }

uint16_t Casilla::get_y() const { return y; }
