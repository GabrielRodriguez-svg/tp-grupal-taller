#ifndef __GAME_OPERATIONS_H__
#define __GAME_OPERATIONS_H__

#include <cstdint>

using EntityID = uint16_t;

namespace ClientOp {

using SlotIDX = uint8_t;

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
    LEAVE_GAME = 0x1E,
};


}  // namespace ClientOp

namespace ServerOp {
// son las respuestas/operaciones que le manda el server al cliente
enum class GameOperations : uint8_t {

    /* MAPA */
    WELCOME = 0x80,
    ZONE_INFO = 0x81,
    ZONE_STATE = 0x82,
    TILES_CHANGED = 0x83,
    WORLD_MAP = 0x96,

    /* ENTIDADES */
    ENTITY_ADDED = 0x84,
    ENTITY_REMOVED = 0x85,
    SNAPSHOT = 0x86,

    /* JUGADOR */
    SELF_STATS = 0x87,
    INVENTORY = 0x88,
    CHEST_CONTENT = 0x89,
    CLOCK = 0x8A,

    /* DÍA */
    DAY_ENDED = 0x8B,
    DAY_OK_PROGRESS = 0x8C,
    DAY_STARTED = 0x8D,

    /* SOCIAL */
    CHAT_MESSAGE = 0x8E,
    GIFT_OFFER = 0x8F,
    GIFT_RESULT = 0x90,

    ACTION_RESULT = 0x91,
    /* MAPA DEL MUNDO */
    PLAYERS_ON_MAP = 0x92,

    /* CENTRO COMUNITARIO */
    CENTER_STATE = 0x93,
    GAME_COMPLETED = 0x94,
    MULTIPLAYER_CODE = 0x95
};
}  // namespace ServerOp


#endif  // __GAME_OPERATIONS_H__
