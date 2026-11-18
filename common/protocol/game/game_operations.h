#ifndef __GAME_OPERATIONS_H__
#define __GAME_OPERATIONS_H__

#include <cstdint>


namespace ClientOp {

using SlotIDX = uint8_t;
using EntityID = uint32_t;
using DirectionFlag = uint8_t;

// son las operaciones que hace un cliente y le manda al server las intenciones
enum class GameOperations : uint8_t {
    MOVE = 0x10,
    USE_ITEM = 0x11,
    INTERACT_TILE = 0x12,
    INTERACT_ENTITY = 0x13,
    SWAP_SLOTS = 0x14,
    // operación para mover un ítem sea de cofre a inventario o inventario a cofre
    CHEST_TRANSFER = 0x15,
    SEND_CHAT = 0x16,
    GIVE_GIFT = 0x17,    // manda el regalo a otro jugador
    ANSWER_GIFT = 0x18,  // operacion que decide si acepta el regalo o no
    DAY_OK = 0x19,
    DONATE_ITEM = 0x1A,               // dona items al centro comunitario
    DONATE_COINS = 0x1B,              // dona monedas al centro comunitario
    WORLD_MAP = 0x1C,                 // pide el mapa del mundo
    REQUEST_MULTIPLAYER_CODE = 0x1D,  // pide el codigo multijugador del server
};


}  // namespace ClientOp

namespace ServerOp {
// son las respuestas/operaciones que le manda el server al cliente
enum class GameOperations : uint8_t {

};
}  // namespace ServerOp


#endif  // __GAME_OPERATIONS_H__
