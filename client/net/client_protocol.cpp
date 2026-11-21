#include "net/client_protocol.h"

#include <stdexcept>
#include <string>
#include <utility>

ClientProtocol::ClientProtocol(Socket&& skt): SVYProtocol(std::move(skt)) {}

LobbyStatus ClientProtocol::recv_status() { return static_cast<LobbyStatus>(recv_uint8_t()); }

std::vector<GameInfo> ClientProtocol::list_games() {
    send_operation(LobbyOperation::LIST_GAMES);

    const uint16_t count = recv_uint16_t();
    std::vector<GameInfo> games;
    games.reserve(count);
    for (uint16_t i = 0; i < count; ++i) {
        const GameID id = recv_uint16_t();
        const uint8_t players = recv_uint8_t();
        const uint8_t max_players = recv_uint8_t();
        std::string name;
        recv_string(name);
        const bool multiplayer = recv_uint8_t() != 0;
        games.push_back({id, std::move(name), multiplayer, players, max_players});
    }
    return games;
}

std::vector<MapInfo> ClientProtocol::list_maps() {
    send_operation(LobbyOperation::LIST_MAPS);

    const uint16_t count = recv_uint16_t();
    std::vector<MapInfo> maps;
    maps.reserve(count);
    for (uint16_t i = 0; i < count; ++i) {
        const MapID id = static_cast<MapID>(recv_uint8_t());
        std::string name;
        recv_string(name);
        maps.push_back({id, std::move(name)});
    }
    return maps;
}

LobbyStatus ClientProtocol::create_game(const CreateRequestDTO& request, GameID& game_id) {
    send_operation(LobbyOperation::CREATE_GAME);
    send_string(request.game_name);
    send_string(request.character_name);
    send_uint8_t(request.map_id);
    send_appearance(request.appearance);

    const LobbyStatus status = recv_status();
    if (status == LobbyStatus::SUCCESS) {
        game_id = recv_uint16_t();
    }
    return status;
}

LobbyStatus ClientProtocol::join_game(const JoinRequestDTO& request, GameID& game_id) {
    send_operation(LobbyOperation::JOIN_GAME);
    send_string(request.code);
    send_string(request.character_name);
    send_appearance(request.appearance);

    const LobbyStatus status = recv_status();
    if (status == LobbyStatus::SUCCESS) {
        game_id = recv_uint16_t();
    }
    return status;
}

LobbyStatus ClientProtocol::resume_game(const ResumeRequestDTO& request) {
    send_operation(LobbyOperation::RESUME_GAME);
    send_uint16_t(request.game_id);
    send_string(request.character_name);
    return recv_status();
}

LobbyStatus ClientProtocol::check_code(const std::string& code) {
    send_operation(LobbyOperation::CHECK_CODE);
    send_string(code);
    return recv_status();
}

void ClientProtocol::send_request(const ClientRequest&) {
    // TODO(game): serializar el request cuando este definido el protocolo del juego
    throw std::logic_error("ClientProtocol::send_request sin implementar");
}

ServerOp::ServerMessage ClientProtocol::recv_message() {
    // TODO(game): leer ZONE_INFO / ZONE_STATE cuando conectemos el juego
    throw std::logic_error("ClientProtocol::recv_message sin implementar");
}

// private methods

void ClientProtocol::send_operation(LobbyOperation operation) {
    send_uint8_t(static_cast<uint8_t>(operation));
}

void ClientProtocol::send_color(const Color& color) {
    send_uint8_t(color.red);
    send_uint8_t(color.green);
    send_uint8_t(color.blue);
}

void ClientProtocol::send_appearance(const AppearanceDTO& appearance) {
    send_uint8_t(static_cast<uint8_t>(appearance.hairstyle));
    send_color(appearance.hair_color);
    send_uint8_t(static_cast<uint8_t>(appearance.accessory));
    send_uint8_t(static_cast<uint8_t>(appearance.hat));
    send_uint8_t(static_cast<uint8_t>(appearance.pants));
    send_color(appearance.pants_color);
    send_uint8_t(static_cast<uint8_t>(appearance.shirt));
}
