#include "entry_intent.h"

#include <stdexcept>
#include <utility>

EntryIntent::EntryIntent(Kind kind, std::string game_name, MapID map_id, std::string code):
        kind(kind), game_name(std::move(game_name)), map_id(map_id), code(std::move(code)) {}

EntryIntent EntryIntent::new_game(std::string game_name, MapID map_id) {
    return EntryIntent(Kind::NEW_GAME, std::move(game_name), map_id, "");
}

EntryIntent EntryIntent::join_with_code(std::string code) {
    return EntryIntent(Kind::JOIN_WITH_CODE, "", 0, std::move(code));
}

LobbyStatus EntryIntent::enter(Connection& connection, const std::string& character_name,
                               const AppearanceDTO& appearance, GameID& game_id) const {
    switch (kind) {
        case Kind::NEW_GAME:
            return connection.create_game(
                    CreateRequestDTO(std::string(game_name), std::string(character_name),
                                     MapID(map_id), AppearanceDTO(appearance)),
                    game_id);
        case Kind::JOIN_WITH_CODE:
            return connection.join_game(
                    JoinRequestDTO(code, character_name, AppearanceDTO(appearance)), game_id);
        default:
            throw std::logic_error("EntryIntent con un tipo desconocido");
    }
}
