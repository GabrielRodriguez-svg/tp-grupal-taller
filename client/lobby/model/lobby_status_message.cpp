#include "lobby/model/lobby_status_message.h"

QString lobby_status_message(LobbyStatus status) {
    switch (status) {
        case LobbyStatus::SUCCESS:
            return "La operacion se realizo correctamente.";
        case LobbyStatus::INVALID_CODE:
            return "El codigo no corresponde a ninguna partida.";
        case LobbyStatus::GAME_FULL:
            return "La partida esta llena.";
        case LobbyStatus::NAME_TAKEN:
            return "Ya hay un personaje con ese nombre en la partida.";
        case LobbyStatus::GAME_NOT_FOUND:
            return "No se encontro la partida.";
        case LobbyStatus::PLAYER_NOT_FOUND:
            return "No se encontro tu personaje en esa partida.";
        case LobbyStatus::PLAYER_ALREADY_CONNECTED:
            return "Ese personaje ya esta conectado.";
        case LobbyStatus::MAP_NOT_FOUND:
            return "El mapa elegido ya no existe.";
        case LobbyStatus::INVALID_DATA:
            return "Los datos ingresados no son validos.";
        case LobbyStatus::INVALID_OPERATION:
            return "Error interno: el servidor no reconocio la operacion.";
    }
    return QString("Error desconocido del servidor (codigo %1).").arg(static_cast<int>(status));
}
