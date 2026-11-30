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

    uint16_t get_x_tile() const;

    uint16_t get_y_tile() const;

    bool operator==(const Position& other) const;

    bool operator<(const Position& other) const;

    /* Constructor por copia*/  // --> usado para cuando se retorna en movimiento la misma posición
                                // (copia de la misma)
    Position(const Position& other) {
        x = other.x;
        y = other.y;
    }

    /* Operador asignación de position */
    Position& operator=(const Position& other) {
        if (this != &other) {
            x = other.x;
            y = other.y;
        }
        return *this;
    }
};

#endif  // __POSITION_H__
