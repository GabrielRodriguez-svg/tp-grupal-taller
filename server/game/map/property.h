#ifndef __PROPERTY_H__
#define __PROPERTY_H__

struct Property {
    const bool is_solid;
    const bool is_trigger;  // boleano que indica is realiza una accion,
                            // por ejemplo una puerta que cambia de zona a la casa
};

#endif  // __PROPERTY_H__
