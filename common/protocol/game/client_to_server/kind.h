#ifndef __KIND_H__
#define __KIND_H__

#include <cstdint>

enum class KindMessage : uint8_t {
    BROADCAST = 0x00,
    PRIVATE = 0x01,
    NPC_COMMAND = 0x02,
    SYSTEM = 0x03,  // solo los manda el server éste; para hacer algo como "Gabi se
                    // conectó/desconectó" respuesta a un cheat "Vida seteada a 5". "comando
                    // desconocido" "se completó el set de la sala de cultivos" ... etc
    CHEAT = 0x04
};

#endif  // __KIND_H__
