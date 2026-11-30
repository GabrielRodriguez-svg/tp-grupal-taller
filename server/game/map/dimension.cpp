#include "dimension.h"

#include <cstdint>

Dimension::Dimension(const uint16_t width, const uint16_t height): width(width), height(height) {
    if (width == 0 || height == 0) {
        throw InvalidDimensions();
    }
}

uint16_t Dimension::get_width() const { return width; }

uint16_t Dimension::get_height() const { return height; }
