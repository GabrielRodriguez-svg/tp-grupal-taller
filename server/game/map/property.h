#ifndef __PROPERTY_H__
#define __PROPERTY_H__

#include <cstdint>

struct TileProperty {
    const bool is_solid;    // para colisiones
    const bool is_trigger;  // boleano que indica is realiza una accion,
                            // por ejemplo una puerta que cambia de zona a la casa
    const bool is_tillable;
    const bool is_placeable;  // indica si en el tile se puede ubicar algo
};


struct DecorationProperty {
    const bool is_solid;
    const uint16_t width_dimension;
    const uint16_t height_dimension;
};


#endif  // __PROPERTY_H__
