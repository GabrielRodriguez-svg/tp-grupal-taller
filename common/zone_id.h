#ifndef __ZONE_ID__
#define __ZONE_ID__

#include <cstdint>

//

enum class ZoneID : uint8_t {
    GRANJA = 0x01,              // la zona principal, donde se siembre
    CAVERNA = 0x02,             // la caverna es la zona de mina y pelea (mazmorra)
    CENTRO_COMUNITARIO = 0x03,  // el centro comunitario es un edificio (otra zona)
    PUEBLO = 0x04               // el pueblo representa la zona con todas las casas del pueblo
};

#endif  // __ZONE_ID__
