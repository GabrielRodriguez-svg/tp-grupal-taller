#include "lobby/lobby_status_text.h"

QString LobbyStatusText::describe(LobbyStatus status) {
    switch (status) {
        case LobbyStatus::SUCCESS:
            return "La operación se realizó correctamente.";
        case LobbyStatus::VALID_CODE:
            return "El código corresponde a una partida existente.";
        case LobbyStatus::INVALID_CODE:
            return "El código no corresponde a ninguna partida.";
        case LobbyStatus::GAME_FULL:
            return "La partida está llena.";
        case LobbyStatus::NAME_TAKEN:
            return "Ya hay un personaje con ese nombre en la partida.";
        case LobbyStatus::GAME_NOT_FOUND:
            return "No se encontró la partida.";
        case LobbyStatus::PLAYER_NOT_FOUND:
            return "No se encontró tu personaje en esa partida.";
        case LobbyStatus::PLAYER_ALREADY_CONNECTED:
            return "Ese personaje ya está conectado.";
        case LobbyStatus::MAP_NOT_FOUND:
            return "El mapa elegido ya no existe.";
        case LobbyStatus::INVALID_DATA:
            return "Los datos ingresados no son válidos.";
        case LobbyStatus::INVALID_OPERATION:
            return "Error interno: el servidor no reconoció la operación.";
    }
    return QString("Error desconocido del servidor (código %1).").arg(static_cast<int>(status));
}
