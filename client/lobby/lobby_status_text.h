#ifndef CLIENT_LOBBY_LOBBY_STATUS_TEXT_H_
#define CLIENT_LOBBY_LOBBY_STATUS_TEXT_H_

#include <QString>

#include "common/protocol/lobby/lobby_protocol.h"

/*
    Traduce los estados que devuelve el servidor en el lobby a mensajes para mostrarle al jugador.
*/
class LobbyStatusText {
public:
    LobbyStatusText() = delete;

    static QString describe(LobbyStatus status);
};

#endif  // CLIENT_LOBBY_LOBBY_STATUS_TEXT_H_
