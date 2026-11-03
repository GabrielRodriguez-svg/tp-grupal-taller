#include "dimension.h"

Dimension::Dimension(const uint32_t width, const uint32_t height): width(width), height(height) {
    if (width == 0 || height == 0) {
        throw InvalidDimensions();
    }
}

uint32_t Dimension::get_width() const { return width; }

uint32_t Dimension::get_height() const { return height; }
