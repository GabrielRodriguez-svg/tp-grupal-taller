#ifndef CLIENT_LOBBY_MODEL_ENTRY_INTENT_H
#define CLIENT_LOBBY_MODEL_ENTRY_INTENT_H

#include <string>

#include "common/constants.h"
#include "common/map/map_info.h"
#include "common/protocol/lobby/appearance_dto.h"
#include "common/protocol/lobby/lobby_protocol.h"
#include "net/connection.h"

/*
    Clase que guarda los datos ingresados/seleccionados por el usuario mientras espera que se
   confirme la customización del personaje.
*/
class EntryIntent {
private:
    enum class Kind { NEW_GAME, JOIN_WITH_CODE };

    Kind kind;
    std::string game_name;
    MapID map_id;
    std::string code;

    EntryIntent(Kind kind, std::string game_name, MapID map_id, std::string code);

public:
    static EntryIntent new_game(std::string game_name, MapID map_id);
    static EntryIntent join_with_code(std::string code);

    LobbyStatus enter(Connection& connection, const std::string& character_name,
                      const AppearanceDTO& appearance, GameID& game_id) const;
};

#endif  // CLIENT_LOBBY_MODEL_ENTRY_INTENT_H
