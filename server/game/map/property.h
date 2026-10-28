#ifndef __PROPERTY_H__
#define __PROPERTY_H__

struct Property {
    const bool is_solid;    // para colisiones
    const bool is_trigger;  // boleano que indica is realiza una accion,
                            // por ejemplo una puerta que cambia de zona a la casa
    const bool is_tillable;
};

#endif  // __PROPERTY_H__
