#include "server_protocol.h"

#include <algorithm>
#include <cmath>
#include <cstdint>
#include <optional>
#include <string>
#include <utility>
#include <vector>

#include <sys/socket.h>

#include "common/constants.h"
#include "common/entity/entity_kind.h"
#include "common/map/layer_info.h"
#include "common/map/map_info.h"
#include "common/map/tile_info.h"
#include "common/protocol.h"
#include "common/protocol/game/client_to_server/answer_gift.h"
#include "common/protocol/game/client_to_server/chest_transfer.h"
#include "common/protocol/game/client_to_server/day_ok.h"
#include "common/protocol/game/client_to_server/donate_coins.h"
#include "common/protocol/game/client_to_server/donate_item.h"
#include "common/protocol/game/client_to_server/give_gift.h"
#include "common/protocol/game/client_to_server/interact_entity.h"
#include "common/protocol/game/client_to_server/interact_tile.h"
#include "common/protocol/game/client_to_server/kind.h"
#include "common/protocol/game/client_to_server/leave_game.h"
#include "common/protocol/game/client_to_server/move.h"
#include "common/protocol/game/client_to_server/multiplayer_code.h"
#include "common/protocol/game/client_to_server/send_chat.h"
#include "common/protocol/game/client_to_server/swap_slots.h"
#include "common/protocol/game/client_to_server/use_item.h"
#include "common/protocol/game/client_to_server/world_map.h"
#include "common/protocol/game/direction.h"
#include "common/protocol/game/game_info.h"
#include "common/protocol/game/game_operations.h"
#include "common/protocol/game/server_to_client/action_result.h"
#include "common/protocol/game/server_to_client/center_state.h"
#include "common/protocol/game/server_to_client/chat_message.h"
#include "common/protocol/game/server_to_client/chest_content.h"
#include "common/protocol/game/server_to_client/clock.h"
#include "common/protocol/game/server_to_client/day_ended.h"
#include "common/protocol/game/server_to_client/day_ok_progress.h"
#include "common/protocol/game/server_to_client/day_started.h"
#include "common/protocol/game/server_to_client/entity_added.h"
#include "common/protocol/game/server_to_client/entity_removed.h"
#include "common/protocol/game/server_to_client/gift_offer.h"
#include "common/protocol/game/server_to_client/gift_result.h"
#include "common/protocol/game/server_to_client/inventory_dto.h"
#include "common/protocol/game/server_to_client/multiplayer_code.h"
#include "common/protocol/game/server_to_client/players_on_map.h"
#include "common/protocol/game/server_to_client/self_stats.h"
#include "common/protocol/game/server_to_client/snapshot.h"
#include "common/protocol/game/server_to_client/tiles_changed.h"
#include "common/protocol/game/server_to_client/welcome.h"
#include "common/protocol/game/server_to_client/world_map.h"
#include "common/protocol/game/server_to_client/zone_info.h"
#include "common/protocol/game/server_to_client/zone_state.h"
#include "common/protocol/inventory/item_info.h"
#include "common/protocol/lobby/appearance_dto.h"
#include "common/protocol/lobby/appearance_ids.h"
#include "common/protocol/lobby/check_code.h"
#include "common/protocol/lobby/color.h"
#include "common/protocol/lobby/create_request.h"
#include "common/protocol/lobby/join_request.h"
#include "common/protocol/lobby/lobby_protocol.h"
#include "common/protocol/lobby/resume_request.h"
#include "common/socket.h"
#include "common/socket_closed_error.h"

ServerProtocol::ServerProtocol(Socket&& skt): SVYProtocol(std::move(skt)) {}

ServerProtocol::ServerProtocol(std::unique_ptr<ByteStream> stream):
        SVYProtocol(std::move(stream)) {}

void ServerProtocol::shutdown() { stream->shutdown(SHUT_RDWR); }

uint16_t ServerProtocol::encode_position(float tiles) {
    const float scaled = std::round(tiles * POSITION_SCALE);
    const float clamped = std::clamp(scaled, 0.0f, 65535.0f);
    return static_cast<uint16_t>(clamped);
}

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

CheckCodeDTO ServerProtocol::recv_check_code() {
    std::string code;
    recv_string(code);
    return CheckCodeDTO(code);
}

void ServerProtocol::send_lobby_status(const LobbyStatus& status) {
    send_uint8_t(static_cast<uint8_t>(status));
}

void ServerProtocol::send_game_id(const GameID& game_id) { send_uint16_t(game_id); }

/*

GAME OPERATION SECTION

*/

/* PRIVATE */


void ServerProtocol::send_runtime_tiles(const std::vector<TileRuntimeInfo>& tiles) {
    send_uint16_t(tiles.size());
    for (const auto& tile_run_info: tiles) {
        send_uint16_t(tile_run_info.x_tile_position);
        send_uint16_t(tile_run_info.y_tile_position);
        send_uint8_t(static_cast<uint8_t>(tile_run_info.type));
        send_uint8_t(static_cast<uint8_t>(tile_run_info.sub_type));
        send_uint8_t(static_cast<uint8_t>(tile_run_info.grow_state));
        send_uint8_t(static_cast<uint8_t>(tile_run_info.flags));
    }
}

void ServerProtocol::send_layers(const std::vector<LayerInfo>& layers) {
    send_uint8_t(layers.size());

    for (const auto& layer: layers) {
        send_uint8_t(static_cast<uint8_t>(layer.layer_type));

        // tiles = width * height
        for (const auto& tile: layer.tiles) {
            send_uint8_t(static_cast<uint8_t>(tile.type));
        }
    }
}

void ServerProtocol::send_color(const Color& color) {
    send_uint8_t(color.red);
    send_uint8_t(color.green);
    send_uint8_t(color.blue);
}

void ServerProtocol::send_appearance_dto(const AppearanceDTO& appear_dto) {
    send_uint8_t(static_cast<uint8_t>(appear_dto.hairstyle));
    send_color(appear_dto.hair_color);
    send_uint8_t(static_cast<uint8_t>(appear_dto.accessory));
    send_uint8_t(static_cast<uint8_t>(appear_dto.hat));
    send_uint8_t(static_cast<uint8_t>(appear_dto.pants));
    send_color(appear_dto.pants_color);
    send_uint8_t(static_cast<uint8_t>(appear_dto.shirt));
}

void ServerProtocol::send_operation(const ServerOp::GameOperations& operation) {
    send_uint8_t(static_cast<uint8_t>(operation));
}

void ServerProtocol::send_slot(const SlotInfo& slot) {
    send_uint8_t(slot.info.item_type);
    send_uint8_t(slot.info.subtype);
    send_uint8_t(slot.info.quality);
    send_uint8_t(slot.amount);
}

void ServerProtocol::send_slots(const std::vector<SlotInfo>& all_slots) {
    send_uint8_t(all_slots.size());

    for (const auto& slot: all_slots) {
        send_slot(slot);
    }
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

ChestTransferDTO ServerProtocol::recv_chest_transfer_request() {
    auto x_tile_target = recv_uint16_t();
    auto y_tile_target = recv_uint16_t();

    // true si es del cofre al inventario, false si es del inventario al cofre
    auto is_from_chest = static_cast<bool>(recv_uint8_t());
    auto slot_idx = recv_uint8_t();
    auto amount = recv_uint8_t();

    return ChestTransferDTO(x_tile_target, y_tile_target, is_from_chest, slot_idx, amount);
}

SendChatDTO ServerProtocol::recv_send_chat_request() {
    auto kind = static_cast<KindMessage>(recv_uint8_t());
    std::string text_or_recipient;
    recv_string(text_or_recipient);
    if (kind == KindMessage::PRIVATE || kind == KindMessage::NPC_COMMAND) {
        std::string text;
        recv_string(text);
        return SendChatDTO(kind, text_or_recipient, text);
    }

    return SendChatDTO(kind, text_or_recipient);
}

GiveGiftDTO ServerProtocol::recv_give_gift_request() {
    auto slot_idx = recv_uint8_t();
    auto amount = recv_uint16_t();
    auto entity_id = recv_uint16_t();

    return GiveGiftDTO(slot_idx, amount, entity_id);
}

AnswerGiftDTO ServerProtocol::recv_answer_gift_request() {
    auto gift_id = recv_uint16_t();
    auto answer_type = static_cast<AnswerType>(recv_uint8_t());

    return AnswerGiftDTO(gift_id, answer_type);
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

ClientOp::MultiplayerCodeDTO ServerProtocol::recv_multiplayer_code_request() {
    return ClientOp::MultiplayerCodeDTO();
}

LeaveGameDTO ServerProtocol::recv_leave_game_request() { return LeaveGameDTO(); }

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
    send_layers(zone_info.layers);
}

void ServerProtocol::send_zone_state(const ZoneStateDTO& zone_state) {
    send_operation(ServerOp::GameOperations::ZONE_STATE);
    send_runtime_tiles(zone_state.tiles);
}

void ServerProtocol::send_tiles_changed(const TilesChangedDTO& tiles_changed) {
    send_operation(ServerOp::GameOperations::TILES_CHANGED);
    send_runtime_tiles(tiles_changed.all_tiles_changed);
}

void ServerProtocol::send_world_map(const ServerOp::WorldMapDTO& world_map) {
    send_operation(ServerOp::GameOperations::WORLD_MAP);

    send_uint8_t(world_map.all_zones.size());
    for (const auto& zone: world_map.all_zones) {
        send_uint8_t(static_cast<uint8_t>(zone.type));
        send_uint16_t(zone.width);
        send_uint16_t(zone.height);

        // per subzone
        send_uint8_t(zone.subzones.size());
        for (const auto& subzone: zone.subzones) {
            send_uint8_t(subzone.id);
            send_layers(subzone.layers);
        }
    }
}

void ServerProtocol::send_entity_added(const EntityAddedDTO& entity_added) {
    send_operation(ServerOp::GameOperations::ENTITY_ADDED);

    send_uint16_t(static_cast<uint16_t>(entity_added.entity_info.entity));
    send_uint8_t(static_cast<uint8_t>(entity_added.entity_info.kind));
    send_uint8_t(entity_added.entity_info.sub_type);
    send_uint16_t(encode_position(entity_added.entity_info.x_position));
    send_uint16_t(encode_position(entity_added.entity_info.y_position));
    send_uint8_t(static_cast<uint8_t>(entity_added.entity_info.direction));
    send_uint8_t(static_cast<uint8_t>(entity_added.entity_info.state));
    send_uint8_t(static_cast<uint8_t>(entity_added.entity_info.flags));

    if (entity_added.entity_info.kind == EntityKind::PLAYER) {
        const auto& player_info = entity_added.entity_info.player_info.value();
        send_string(player_info.name);
        send_appearance_dto(player_info.appear_dto);
    } else if (entity_added.entity_info.kind == EntityKind::DROPPED_ITEM) {
        const auto& item_droped = entity_added.entity_info.slot_info.value();
        send_slot(item_droped);
    }
}

void ServerProtocol::send_entity_removed(const EntityRemovedDTO& entity_removed) {
    send_operation(ServerOp::GameOperations::ENTITY_REMOVED);

    send_uint16_t(entity_removed.entity);
    send_uint8_t(static_cast<uint8_t>(entity_removed.reason));
}

void ServerProtocol::send_snapshot(const SnapshotDTO& snpt) {
    send_operation(ServerOp::GameOperations::SNAPSHOT);

    send_uint16_t(snpt.entities.size());  // size of entities

    for (const auto& base_entity_info: snpt.entities) {
        send_uint16_t(base_entity_info.entity);
        send_uint16_t(encode_position(base_entity_info.x_position));
        send_uint16_t(encode_position(base_entity_info.y_position));
        send_uint8_t(static_cast<uint8_t>(base_entity_info.direction));
        send_uint8_t(static_cast<uint8_t>(base_entity_info.state));
        send_uint8_t(base_entity_info.flags);
    }
}

void ServerProtocol::send_self_stats(const SelfStatsDTO& self_stats) {
    send_operation(ServerOp::GameOperations::SELF_STATS);

    send_uint16_t(self_stats.actual_health);
    send_uint16_t(self_stats.max_health);
    send_uint16_t(self_stats.actual_energy);
    send_uint16_t(self_stats.max_energy);
    send_uint32_t(self_stats.actual_coins);
}

void ServerProtocol::send_inventory(const InventoryDTO& inventory) {
    send_operation(ServerOp::GameOperations::INVENTORY);

    send_slots(inventory.all_inventory);
}

void ServerProtocol::send_chest_content(const ChestContentDTO& chest_content) {
    send_operation(ServerOp::GameOperations::CHEST_CONTENT);

    send_uint16_t(chest_content.x_tile_position);
    send_uint16_t(chest_content.y_tile_position);
    send_slots(chest_content.items_in_chest);
}

void ServerProtocol::send_clock(const ClockDTO& clock) {
    send_operation(ServerOp::GameOperations::CLOCK);

    send_uint16_t(clock.day);
    send_uint16_t(clock.minutes);
}

void ServerProtocol::send_day_ended(const DayEndedDTO& day_ended) {
    send_operation(ServerOp::GameOperations::DAY_ENDED);

    send_uint8_t(static_cast<uint8_t>(day_ended.reason));
}

void ServerProtocol::send_day_ok_progress(const DayOkProgressDTO& day_ok_progress) {
    send_operation(ServerOp::GameOperations::DAY_OK_PROGRESS);

    send_uint8_t(day_ok_progress.confirmed);
    send_uint8_t(day_ok_progress.total);
}

void ServerProtocol::send_day_started(const DayStartedDTO& day_started) {
    send_operation(ServerOp::GameOperations::DAY_STARTED);

    send_uint16_t(day_started.day);
}

void ServerProtocol::send_chat_message(const ChatMessageDTO& chat_message) {
    send_operation(ServerOp::GameOperations::CHAT_MESSAGE);

    send_uint8_t(static_cast<uint8_t>(chat_message.kind));
    send_string(chat_message.sender);
    send_string(chat_message.text);
}

void ServerProtocol::send_gift_offer(const GiftOfferDTO& gift_offer) {
    send_operation(ServerOp::GameOperations::GIFT_OFFER);

    send_uint16_t(gift_offer.gift_id);
    send_string(gift_offer.from);
    send_slot(gift_offer.item);
}

void ServerProtocol::send_gift_result(const GiftResultDTO& gift_result) {
    send_operation(ServerOp::GameOperations::GIFT_RESULT);

    send_uint16_t(gift_result.gift_id);
    send_uint8_t(static_cast<uint8_t>(gift_result.result));
}

void ServerProtocol::send_player_on_map(const PlayersOnMapDTO& players) {
    send_operation(ServerOp::GameOperations::PLAYERS_ON_MAP);

    send_uint8_t(static_cast<uint8_t>(players.all_players_on_map.size()));
    for (const auto& player: players.all_players_on_map) {
        send_uint16_t(player.entity);
        send_string(player.name);
        send_uint8_t(static_cast<uint8_t>(player.zone));
        send_uint8_t(static_cast<uint8_t>(player.subzone));
        send_uint16_t(encode_position(player.x_position));
        send_uint16_t(encode_position(player.y_position));
    }
}

void ServerProtocol::send_center_state(const CenterStateDTO& center_state) {
    send_operation(ServerOp::GameOperations::CENTER_STATE);

    send_uint8_t(center_state.all_sets.size());
    for (const auto& [type, is_completed]: center_state.all_sets) {
        send_uint8_t(static_cast<uint8_t>(type));
        send_uint8_t(static_cast<uint8_t>(is_completed));
    }
}

void ServerProtocol::send_game_completed() {
    send_operation(ServerOp::GameOperations::GAME_COMPLETED);
}

void ServerProtocol::send_multiplayer_code(const ServerOp::MultiplayerCodeDTO& multiplayer_code) {
    send_operation(ServerOp::GameOperations::MULTIPLAYER_CODE);

    send_string(multiplayer_code.code);
}

void ServerProtocol::send_action_result(const ActionResultDTO& action_result) {
    send_operation(ServerOp::GameOperations::ACTION_RESULT);

    // op code es el codigo de la operacion del cliente que quizo realizar, status es el resultado
    // de la operacion
    send_uint8_t(static_cast<uint8_t>(action_result.opcode));
    send_uint8_t(static_cast<uint8_t>(action_result.status));
}
