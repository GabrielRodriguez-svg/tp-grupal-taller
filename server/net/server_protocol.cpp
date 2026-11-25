#include "server_protocol.h"

#include <cstdint>

#include "common/protocol/game/client_to_server/day_ok.h"
#include "common/protocol/game/client_to_server/donate_coins.h"
#include "common/protocol/game/client_to_server/donate_item.h"
#include "common/protocol/game/client_to_server/interact_entity.h"
#include "common/protocol/game/client_to_server/interact_tile.h"
#include "common/protocol/game/client_to_server/kind.h"
#include "common/protocol/game/client_to_server/move.h"
#include "common/protocol/game/client_to_server/multiplayer_code.h"
#include "common/protocol/game/client_to_server/send_chat.h"
#include "common/protocol/game/client_to_server/swap_slots.h"
#include "common/protocol/game/client_to_server/use_item.h"
#include "common/protocol/game/client_to_server/world_map.h"
#include "common/protocol/game/direction.h"
#include "common/protocol/game/game_operations.h"
#include "common/protocol/game/server_to_client/welcome.h"

ServerProtocol::ServerProtocol(Socket&& skt): SVYProtocol(std::move(skt)) {}

/*

LOBBY OPERATION SECTION

*/

/* PRIVATE */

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

/* PUBLIC */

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

/* PRIVATE */

void ServerProtocol::send_operation(const ServerOp::GameOperations& operation) {
    send_uint8_t(static_cast<uint8_t>(operation));
}


/* PUBLIC */

std::optional<ClientOp::GameOperations> ServerProtocol::recv_game_operation() {
    try {
        return static_cast<ClientOp::GameOperations>(recv_uint8_t());
    } catch (const SocketClosedError& se) {
        return std::nullopt;
    }
}

MoveDTO ServerProtocol::recv_move_request() {
    auto direction = static_cast<Direction>(recv_uint8_t());
    return MoveDTO(direction);
}

UseItemDTO ServerProtocol::recv_use_item_request() {
    auto slot_idx = recv_uint8_t();
    auto x_tile_target = recv_uint16_t();
    auto y_tile_target = recv_uint16_t();

    return UseItemDTO(slot_idx, x_tile_target, y_tile_target);
}

InteractTileDTO ServerProtocol::recv_interact_tile_request() {
    auto x_tile_target = recv_uint16_t();
    auto y_tile_target = recv_uint16_t();

    return InteractTileDTO(x_tile_target, y_tile_target);
}

InteractEntityDTO ServerProtocol::recv_interact_entity_request() {
    auto entity_id = recv_uint16_t();
    return InteractEntityDTO(entity_id);
}

SwapSlotsDTO ServerProtocol::recv_swap_slots_request() {
    auto slot_idx_1 = recv_uint8_t();
    auto slot_idx_2 = recv_uint8_t();

    return SwapSlotsDTO(slot_idx_1, slot_idx_2);
}

DayOkDTO ServerProtocol::recv_day_ok_response() { return DayOkDTO(); }

DonateItemDTO ServerProtocol::recv_donate_item_request() {
    auto slot_idx = recv_uint8_t();
    auto amount = recv_uint8_t();

    return DonateItemDTO(slot_idx, amount);
}

DonateCoinsDTO ServerProtocol::recv_donate_coins_request() {
    auto amount_to_donate = recv_uint32_t();
    return DonateCoinsDTO(amount_to_donate);
}

ClientOp::WorldMapDTO ServerProtocol::recv_world_map_request() {
    auto is_subscribed = static_cast<bool>(recv_uint8_t());
    return ClientOp::WorldMapDTO(is_subscribed);
}

ClientOp::MultiplayerCodeDTO recv_multiplayer_code_request() {
    return ClientOp::MultiplayerCodeDTO();
}

SendChatDTO ServerProtocol::recv_send_chat_request() {
    auto kind_chat = static_cast<KindMessage>(recv_uint8_t());
    std::string text_or_receipt;  // era un string del texto o del receptor si era privado
    recv_string(text_or_receipt);

    if (kind_chat == KindMessage::PRIVATE) {
        std::string text;
        recv_string(text);

        return SendChatDTO(kind_chat, text_or_receipt, text);
    }

    return SendChatDTO(kind_chat, text_or_receipt);
}


void ServerProtocol::send_welcome(const WelcomeDTO& welcome) {
    send_operation(ServerOp::GameOperations::WELCOME);

    send_uint16_t(welcome.entity);
}


void ServerProtocol::send_zone_info(const ZoneInfoDTO& zone_info) {
    send_operation(ServerOp::GameOperations::ZONE_INFO);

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

void ServerProtocol::send_zone_state(const ZoneStateDTO& zone_state) {
    send_operation(ServerOp::GameOperations::ZONE_STATE);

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
