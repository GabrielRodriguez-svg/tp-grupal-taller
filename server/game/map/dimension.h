#ifndef __DIMENSION_H__
#define __DIMENSION_H__

#include <cstdint>

#include "error/dimension_error.h"


class Dimension {
private:
    const uint16_t width;
    const uint16_t height;

public:
    Dimension(const uint16_t width, const uint16_t height);

    uint16_t get_width() const;

    uint16_t get_height() const;

    ~Dimension() = default;
};

#endif  // __DIMENSION_H__
