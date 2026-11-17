#include "server_protocol.h"

#include <sys/socket.h>

ServerProtocol::ServerProtocol(Socket&& skt): SVYProtocol(std::move(skt)) {}

/*

LOBBY OPERATION SECTION

*/


AppearanceDTO ServerProtocol::recv_appearance_dto() {
    auto hairstyle = static_cast<HairID>(recv_uint8_t());
    auto accessory = static_cast<AccessoryID>(recv_uint8_t());
    auto hat = static_cast<HatID>(recv_uint8_t());
    auto pants = static_cast<PantsID>(recv_uint8_t());
    auto shirt = static_cast<ShirtID>(recv_uint8_t());

    return AppearanceDTO(hairstyle, accessory, hat, pants, shirt);
}

std::optional<LobbyOperation> ServerProtocol::recv_lobby_operation() {
    try {
        auto oper = recv_uint8_t();
        return static_cast<LobbyOperation>(oper);
    } catch (const SocketClosedError& se) {
        return std::nullopt;
    }
}

CreateRequestDTO ServerProtocol::recv_create_request() {
    std::string game_name;
    std::string character_name;
    recv_string(game_name);
    recv_string(character_name);

    auto map_id = static_cast<MapID>(recv_uint16_t());
    auto appear_dto = recv_appearance_dto();

    return CreateRequestDTO(std::move(game_name), std::move(character_name), std::move(map_id),
                            std::move(appear_dto));
}

ResumeRequestDTO ServerProtocol::recv_resume_request() {
    GameID game_id = recv_uint16_t();  // el id del juego al cual resumir
    std::string character_name{};
    recv_string(character_name);

    return ResumeRequestDTO(game_id, character_name);
}

JoinRequestDTO ServerProtocol::recv_join_request() {
    std::string game_code{};
    std::string character_name{};
    recv_string(game_code);
    recv_string(character_name);

    auto appear_dto = recv_appearance_dto();

    return JoinRequestDTO(game_code, character_name, std::move(appear_dto));
}

void ServerProtocol::send_maps_info(const std::vector<MapInfo>& maps) {
    send_uint16_t(static_cast<uint16_t>(maps.size()));
    for (const auto& map: maps) {
        send_uint8_t(static_cast<uint8_t>(map.id));
        send_string(map.name);  // incluye el mandado del size con el string
    }
}

void ServerProtocol::send_games_info(const std::vector<GameInfo>& games) {
    send_uint16_t(games.size());  // mandar el byte con la cantidad de juegos
    for (const auto& game: games) {
        send_uint16_t(static_cast<uint16_t>(game.game_id));  // id 2 bytes
        send_uint8_t(game.current);                          // jugadores actuales 1 byte
        send_uint8_t(game.required);                         // jugadores requeridos/maximo 1 byte
        send_string(game.game_name);  // nombre del juego; manda el size y la tira de bytes (string)
        send_uint8_t(static_cast<uint8_t>(game.is_multiplayer));  // se castea a 1 byte el booleano
    }
}

void ServerProtocol::send_lobby_status(const LobbyStatus& status) {
    send_uint8_t(static_cast<uint8_t>(status));
}

/*

GAME OPERATION SECTION

*/

// std::optional<GameOperation> ServerProtocol::recv_game_operation() { return std::nullopt; }

// void ServerProtocol::send_snapshot(const Snapshot& snap) {}
