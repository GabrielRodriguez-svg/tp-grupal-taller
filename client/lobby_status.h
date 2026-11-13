#ifndef CLIENT_LOBBY_STATUS_H_
#define CLIENT_LOBBY_STATUS_H_

#include <QString>
#include <cstdint>

enum class LobbyStatus : uint8_t {
    SUCCESS = 0x00,
    INVALID_CODE = 0x01,
    GAME_FULL = 0x02,
    NAME_TAKEN = 0x03,
    GAME_NOT_FOUND = 0x04,
    PLAYER_NOT_FOUND = 0x05,
    PLAYER_ALREADY_CONNECTED = 0x06,
    MAP_NOT_FOUND = 0x07,
    INVALID_DATA = 0x08,
    INVALID_OPERATION = 0x09,
};

QString lobby_status_message(LobbyStatus status);

#endif  // CLIENT_LOBBY_STATUS_H_
