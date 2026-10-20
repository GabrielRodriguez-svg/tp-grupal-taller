#ifndef __CASILLA_H__
#define __CASILLA_H__

#include <cstdint>

class Casilla {
private:
    const uint16_t x;
    const uint16_t y;

public:
    Casilla(const uint16_t x, const uint16_t y);

    uint16_t get_x() const;

    uint16_t get_y() const;
};

#endif  // __CASILLA_H__
