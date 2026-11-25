#ifndef __LOBBY_PROTOCOL_H__
#define __LOBBY_PROTOCOL_H__

#include <cstdint>

enum class LobbyOperation : uint8_t {
    JOIN_GAME = 0x01,    // join with code
    RESUME_GAME = 0x02,  // join game without code (resume game dah)
    LIST_GAMES = 0x03,   // list all games created of server
    LIST_MAPS = 0x04,
    CREATE_GAME = 0x05,
    CHECK_CODE = 0x06
};


enum class LobbyStatus : uint8_t {
    SUCCESS = 0x00,
    INVALID_CODE = 0x01,              // join
    GAME_FULL = 0x02,                 // join
    NAME_TAKEN = 0x03,                // join
    GAME_NOT_FOUND = 0x04,            // resume
    PLAYER_NOT_FOUND = 0x05,          // RESUME
    PLAYER_ALREADY_CONNECTED = 0x06,  // RESUME
    MAP_NOT_FOUND = 0x07,             // create
    INVALID_DATA = 0x08,              // cubre rangos o data invalida de las request
    INVALID_OPERATION = 0x09,
    VALID_CODE = 0x0A
};

#endif  // __LOBBY_PROTOCOL_H__
