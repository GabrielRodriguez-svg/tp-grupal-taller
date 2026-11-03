#ifndef __DIMENTION_H__
#define __DIMENTION_H__

#include <cstdint>

#include "error/dimension_error.h"


class Dimension {
private:
    const uint32_t width;
    const uint32_t height;

public:
    Dimension(const uint32_t width, const uint32_t height);

    uint32_t get_width() const;

    uint32_t get_height() const;

    ~Dimension() = default;
};

#endif  // __DIMENTION_H__
