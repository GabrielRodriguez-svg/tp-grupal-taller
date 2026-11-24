#include "server_protocol.h"

#include <cstdint>

ServerProtocol::ServerProtocol(Socket&& skt): SVYProtocol(std::move(skt)) {}

/*

LOBBY OPERATION SECTION

*/


AppearanceDTO ServerProtocol::recv_appearance_dto() {
    auto hairstyle = static_cast<HairID>(recv_uint8_t());

    auto red_h = recv_uint8_t();
    auto green_h = recv_uint8_t();
    auto blue_h = recv_uint8_t();
    auto hair_color = Color{.red = red_h, .green = green_h, .blue = blue_h};

    auto accessory = static_cast<AccessoryID>(recv_uint8_t());
    auto hat = static_cast<HatID>(recv_uint8_t());

    auto pants = static_cast<PantsID>(recv_uint8_t());

    auto red_p = recv_uint8_t();
    auto green_p = recv_uint8_t();
    auto blue_p = recv_uint8_t();
    auto pants_color = Color{.red = red_p, .green = green_p, .blue = blue_p};

    auto shirt = static_cast<ShirtID>(recv_uint8_t());

    return AppearanceDTO(hairstyle, hair_color, accessory, hat, pants, pants_color, shirt);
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

    auto map_id = recv_uint8_t();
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

void ServerProtocol::send_game_id(const GameID& game_id) { send_uint16_t(game_id); }

/*

GAME OPERATION SECTION

*/

std::optional<ClientOp::GameOperations> ServerProtocol::recv_game_operation() {
    return std::nullopt;
}


void ServerProtocol::send_zone_info(const ServerOp::ZoneInfoDTO& zone_info) {
    send_uint8_t(static_cast<uint8_t>(ServerOp::GameOperations::ZONE_INFO));
    send_uint8_t(static_cast<uint8_t>(zone_info.zone_type));
    send_uint8_t(zone_info.subzone);
    send_uint16_t(zone_info.width);
    send_uint16_t(zone_info.height);
    send_uint8_t(zone_info.layers.size());
    for (const auto& layer: zone_info.layers) {
        send_uint8_t(static_cast<uint8_t>(layer.layer_type));

        // tiles = width * height
        for (const auto& tile: layer.tiles) {
            send_uint8_t(static_cast<uint8_t>(tile.type));
        }
    }
}

void ServerProtocol::send_zone_state(const ServerOp::ZoneStateDTO& zone_state) {
    send_uint8_t(static_cast<uint8_t>(ServerOp::GameOperations::ZONE_STATE));
    send_uint16_t(zone_state.tiles.size());
    for (const auto& tile_run_info: zone_state.tiles) {
        send_uint16_t(tile_run_info.x_tile_position);
        send_uint16_t(tile_run_info.y_tile_position);
        send_uint8_t(static_cast<uint8_t>(tile_run_info.type));
        send_uint8_t(static_cast<uint8_t>(tile_run_info.sub_type));
        send_uint8_t(static_cast<uint8_t>(tile_run_info.grow_state));
        send_uint8_t(static_cast<uint8_t>(tile_run_info.flags));
    }
}

void ServerProtocol::send_welcome(const ServerOp::WelcomeDTO& welcome) {
    send_uint8_t(static_cast<uint8_t>(ServerOp::GameOperations::WELCOME));
    send_uint16_t(welcome.entity);
}
