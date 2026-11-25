#include "net/client_protocol.h"

#include <stdexcept>
#include <string>
#include <utility>
#include <variant>

ClientProtocol::ClientProtocol(Socket&& skt): SVYProtocol(std::move(skt)) {}

// lobby operations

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

// game operations

void ClientProtocol::send_request(const ClientRequest& request) {
    std::visit([this](const auto& content) { write_request(content); }, request);
}

ServerOp::ServerMessage ClientProtocol::recv_message() {
    const auto operation = static_cast<ServerOp::GameOperations>(recv_uint8_t());
    switch (operation) {
        case ServerOp::GameOperations::ZONE_INFO:
            return ServerOp::ServerMessage(recv_zone_info());
        case ServerOp::GameOperations::ZONE_STATE:
            return ServerOp::ServerMessage(recv_zone_state());
        default:
            throw std::runtime_error("Opcode del servidor no soportado por el cliente");
    }
}

// private methods

void ClientProtocol::send_operation(LobbyOperation operation) {
    send_uint8_t(static_cast<uint8_t>(operation));
}

void ClientProtocol::send_operation(const ClientOp::GameOperations& operation) {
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

LobbyStatus ClientProtocol::recv_status() { return static_cast<LobbyStatus>(recv_uint8_t()); }

ZoneInfoDTO ClientProtocol::recv_zone_info() {
    const ZoneType zone = static_cast<ZoneType>(recv_uint8_t());
    const SubzoneID subzone = recv_uint8_t();
    const uint16_t width = recv_uint16_t();
    const uint16_t height = recv_uint16_t();
    const uint8_t layer_count = recv_uint8_t();
    const size_t tiles_per_layer = static_cast<size_t>(width) * height;

    std::vector<LayerInfo> layers;
    layers.reserve(layer_count);
    for (uint8_t i = 0; i < layer_count; ++i) {
        LayerInfo layer{static_cast<LayerType>(recv_uint8_t()), {}};
        layer.tiles.reserve(tiles_per_layer);
        for (size_t t = 0; t < tiles_per_layer; ++t) {
            layer.tiles.push_back(TileMapInfo{static_cast<TileType>(recv_uint8_t())});
        }
        layers.push_back(std::move(layer));
    }
    return ZoneInfoDTO(zone, subzone, width, height, std::move(layers));
}

ZoneStateDTO ClientProtocol::recv_zone_state() {
    const uint16_t count = recv_uint16_t();

    std::vector<TileRuntimeInfo> tiles;
    tiles.reserve(count);
    for (uint16_t i = 0; i < count; ++i) {
        const uint16_t x = recv_uint16_t();
        const uint16_t y = recv_uint16_t();
        const ContentType type = static_cast<ContentType>(recv_uint8_t());
        const uint8_t sub_type = recv_uint8_t();
        const uint8_t grow_state = recv_uint8_t();
        const uint8_t flags = recv_uint8_t();
        tiles.push_back(TileRuntimeInfo{x, y, type, sub_type, grow_state, flags});
    }
    return ZoneStateDTO(std::move(tiles));
}

void ClientProtocol::write_request(const MoveDTO& move) {
    send_operation(ClientOp::GameOperations::MOVE);
    send_uint8_t(static_cast<uint8_t>(move.direction));
}

void ClientProtocol::write_request(const ClientOp::MultiplayerCodeDTO& /* code */) {
    send_operation(ClientOp::GameOperations::REQUEST_MULTIPLAYER_CODE);
}
