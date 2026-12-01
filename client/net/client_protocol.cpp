#include "net/client_protocol.h"

#include <stdexcept>
#include <string>
#include <utility>
#include <variant>

ClientProtocol::ClientProtocol(Socket&& skt): SVYProtocol(std::move(skt)) {}

ClientProtocol::ClientProtocol(std::unique_ptr<ByteStream> stream):
        SVYProtocol(std::move(stream)) {}

// lobby operations

std::vector<GameEntry> ClientProtocol::list_games() {
    send_operation(LobbyOperation::LIST_GAMES);

    const uint16_t count = recv_uint16_t();
    std::vector<GameEntry> games;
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

ServerMessage ClientProtocol::recv_message() {
    const auto operation = static_cast<ServerOp::GameOperations>(recv_uint8_t());
    switch (operation) {
        case ServerOp::GameOperations::WELCOME:
            return ServerMessage(WelcomeDTO(recv_uint16_t()));
        case ServerOp::GameOperations::ENTITY_ADDED:
            return ServerMessage(recv_entity_added());
        case ServerOp::GameOperations::SNAPSHOT:
            return ServerMessage(recv_snapshot());
        case ServerOp::GameOperations::INVENTORY:
            return ServerMessage(InventoryDTO(recv_slots()));
        case ServerOp::GameOperations::CHEST_CONTENT:
            return ServerMessage(recv_chest_content());
        case ServerOp::GameOperations::GIFT_OFFER:
            return ServerMessage(recv_gift_offer());
        case ServerOp::GameOperations::ZONE_INFO:
            return ServerMessage(recv_zone_info());
        case ServerOp::GameOperations::ZONE_STATE:
            return ServerMessage(recv_zone_state());
        case ServerOp::GameOperations::TILES_CHANGED:
            return ServerMessage(TilesChangedDTO(recv_tiles()));
        case ServerOp::GameOperations::ENTITY_REMOVED:
            return ServerMessage(recv_entity_removed());
        case ServerOp::GameOperations::SELF_STATS:
            return ServerMessage(recv_self_stats());
        case ServerOp::GameOperations::CLOCK:
            return ServerMessage(recv_clock());
        case ServerOp::GameOperations::DAY_ENDED:
            return ServerMessage(DayEndedDTO(static_cast<DayEndedReason>(recv_uint8_t())));
        case ServerOp::GameOperations::DAY_OK_PROGRESS:
            return ServerMessage(recv_day_ok_progress());
        case ServerOp::GameOperations::DAY_STARTED:
            return ServerMessage(DayStartedDTO(recv_uint16_t()));
        case ServerOp::GameOperations::CHAT_MESSAGE:
            return ServerMessage(recv_chat_message());
        case ServerOp::GameOperations::GIFT_RESULT:
            return ServerMessage(recv_gift_result());
        case ServerOp::GameOperations::ACTION_RESULT:
            return ServerMessage(recv_action_result());
        case ServerOp::GameOperations::CENTER_STATE:
            return ServerMessage(recv_center_state());
        case ServerOp::GameOperations::MULTIPLAYER_CODE:
            return ServerMessage(recv_multiplayer_code());
        case ServerOp::GameOperations::WORLD_MAP:
            return ServerMessage(recv_world_map());
        case ServerOp::GameOperations::PLAYERS_ON_MAP:
            return ServerMessage(recv_players_on_map());
        case ServerOp::GameOperations::GAME_COMPLETED:
            return ServerMessage(GameCompletedDTO());
        default:
            throw std::runtime_error("Opcode del servidor no soportado por el cliente");
    }
}

// private methods - lobby operations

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

LobbyStatus ClientProtocol::recv_status() { return static_cast<LobbyStatus>(recv_uint8_t()); }

// private methods - game operations

void ClientProtocol::send_operation(const ClientOp::GameOperations& operation) {
    send_uint8_t(static_cast<uint8_t>(operation));
}

float ClientProtocol::recv_position() {
    return static_cast<float>(recv_uint16_t()) / POSITION_SCALE;
}

SlotInfo ClientProtocol::recv_slot() {
    const uint8_t item_type = recv_uint8_t();
    const uint8_t subtype = recv_uint8_t();
    const uint8_t quality = recv_uint8_t();
    const uint8_t amount = recv_uint8_t();
    return SlotInfo{ItemInfo{item_type, subtype, quality}, amount};
}

std::vector<SlotInfo> ClientProtocol::recv_slots() {
    const uint8_t count = recv_uint8_t();
    std::vector<SlotInfo> all_slots;
    all_slots.reserve(count);
    for (uint8_t i = 0; i < count; ++i) {
        all_slots.push_back(recv_slot());
    }
    return all_slots;
}

AppearanceDTO ClientProtocol::recv_appearance() {
    const auto hairstyle = static_cast<HairID>(recv_uint8_t());
    const uint8_t hair_red = recv_uint8_t();
    const uint8_t hair_green = recv_uint8_t();
    const uint8_t hair_blue = recv_uint8_t();
    const auto accessory = static_cast<AccessoryID>(recv_uint8_t());
    const auto hat = static_cast<HatID>(recv_uint8_t());
    const auto pants = static_cast<PantsID>(recv_uint8_t());
    const uint8_t pants_red = recv_uint8_t();
    const uint8_t pants_green = recv_uint8_t();
    const uint8_t pants_blue = recv_uint8_t();
    const auto shirt = static_cast<ShirtID>(recv_uint8_t());
    return AppearanceDTO(hairstyle, Color{hair_red, hair_green, hair_blue}, accessory, hat, pants,
                         Color{pants_red, pants_green, pants_blue}, shirt);
}

EntityAddedDTO ClientProtocol::recv_entity_added() {
    const EntityID entity = recv_uint16_t();
    const auto kind = static_cast<EntityKind>(recv_uint8_t());
    const uint8_t sub_type = recv_uint8_t();
    const float x_position = recv_position();
    const float y_position = recv_position();
    const auto direction = static_cast<Direction>(recv_uint8_t());
    const auto state = static_cast<EntityState>(recv_uint8_t());
    const uint8_t flags = recv_uint8_t();

    if (kind == EntityKind::PLAYER) {
        std::string name;
        recv_string(name);
        return EntityAddedDTO(AllEntityInfo(entity, kind, sub_type, x_position, y_position,
                                            direction, state, flags,
                                            PlayerInfo(name, recv_appearance())));
    }
    if (kind == EntityKind::DROPPED_ITEM) {
        return EntityAddedDTO(AllEntityInfo(entity, kind, sub_type, x_position, y_position,
                                            direction, state, flags, recv_slot()));
    }
    return EntityAddedDTO(
            AllEntityInfo(entity, kind, sub_type, x_position, y_position, direction, state, flags));
}

SnapshotDTO ClientProtocol::recv_snapshot() {
    const uint16_t count = recv_uint16_t();
    std::vector<BaseEntityInfo> entities;
    entities.reserve(count);
    for (uint16_t i = 0; i < count; ++i) {
        const EntityID entity = recv_uint16_t();
        const float x_position = recv_position();
        const float y_position = recv_position();
        const auto direction = static_cast<Direction>(recv_uint8_t());
        const auto state = static_cast<EntityState>(recv_uint8_t());
        const uint8_t flags = recv_uint8_t();
        entities.emplace_back(entity, x_position, y_position, direction, state, flags);
    }
    return SnapshotDTO(std::move(entities));
}

ChestContentDTO ClientProtocol::recv_chest_content() {
    const uint16_t x = recv_uint16_t();
    const uint16_t y = recv_uint16_t();
    return ChestContentDTO(x, y, recv_slots());
}

GiftOfferDTO ClientProtocol::recv_gift_offer() {
    const uint16_t gift_id = recv_uint16_t();
    std::string from;
    recv_string(from);
    return GiftOfferDTO(gift_id, from, recv_slot());
}

ZoneInfoDTO ClientProtocol::recv_zone_info() {
    const ZoneType zone = static_cast<ZoneType>(recv_uint8_t());
    const SubzoneID subzone = recv_uint8_t();
    const uint16_t width = recv_uint16_t();
    const uint16_t height = recv_uint16_t();
    return ZoneInfoDTO(zone, subzone, width, height,
                       recv_layers(static_cast<size_t>(width) * height));
}


std::vector<TileRuntimeInfo> ClientProtocol::recv_tiles() {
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
    return tiles;
}

ZoneStateDTO ClientProtocol::recv_zone_state() { return ZoneStateDTO(recv_tiles()); }

ClockDTO ClientProtocol::recv_clock() {
    const uint16_t day = recv_uint16_t();
    const uint16_t minutes = recv_uint16_t();
    return ClockDTO(day, minutes);
}

SelfStatsDTO ClientProtocol::recv_self_stats() {
    const uint16_t health = recv_uint16_t();
    const uint16_t max_health = recv_uint16_t();
    const uint16_t energy = recv_uint16_t();
    const uint16_t max_energy = recv_uint16_t();
    const uint32_t coins = recv_uint32_t();
    return SelfStatsDTO(health, max_health, energy, max_energy, coins);
}

EntityRemovedDTO ClientProtocol::recv_entity_removed() {
    const EntityID entity = recv_uint16_t();
    const auto reason = static_cast<EntityRemovedReason>(recv_uint8_t());
    return EntityRemovedDTO{entity, reason};
}

DayOkProgressDTO ClientProtocol::recv_day_ok_progress() {
    const uint8_t confirmed = recv_uint8_t();
    const uint8_t total = recv_uint8_t();
    return DayOkProgressDTO(confirmed, total);
}

ServerOp::MultiplayerCodeDTO ClientProtocol::recv_multiplayer_code() {
    std::string code;
    recv_string(code);
    return ServerOp::MultiplayerCodeDTO(code);
}

ActionResultDTO ClientProtocol::recv_action_result() {
    const auto opcode = static_cast<ClientOp::GameOperations>(recv_uint8_t());
    const auto status = static_cast<ActionResult>(recv_uint8_t());
    return ActionResultDTO(opcode, status);
}

CenterStateDTO ClientProtocol::recv_center_state() {
    const uint8_t count = recv_uint8_t();
    std::vector<std::pair<SetType, bool>> sets;
    sets.reserve(count);
    for (uint8_t i = 0; i < count; ++i) {
        const auto set = static_cast<SetType>(recv_uint8_t());
        const bool completed = recv_uint8_t() != 0;
        sets.emplace_back(set, completed);
    }
    return CenterStateDTO(std::move(sets));
}

ChatMessageDTO ClientProtocol::recv_chat_message() {
    const auto kind = static_cast<KindMessage>(recv_uint8_t());
    std::string sender;
    recv_string(sender);
    std::string text;
    recv_string(text);
    return ChatMessageDTO(kind, sender, text);
}

GiftResultDTO ClientProtocol::recv_gift_result() {
    const uint16_t gift_id = recv_uint16_t();
    const auto result = static_cast<GiftResult>(recv_uint8_t());
    return GiftResultDTO(gift_id, result);
}

std::vector<LayerInfo> ClientProtocol::recv_layers(size_t tiles_per_layer) {
    const uint8_t layer_count = recv_uint8_t();

    std::vector<LayerInfo> layers;
    layers.reserve(layer_count);
    for (uint8_t i = 0; i < layer_count; ++i) {
        LayerInfo layer{static_cast<LayerType>(recv_uint8_t()), {}};
        layer.tiles.reserve(tiles_per_layer);
        for (size_t t = 0; t < tiles_per_layer; ++t) {
            layer.tiles.push_back(TileMapInfo{recv_uint32_t()});
        }
        layers.push_back(std::move(layer));
    }
    return layers;
}

ServerOp::WorldMapDTO ClientProtocol::recv_world_map() {
    const uint8_t zone_count = recv_uint8_t();

    std::vector<ServerOp::ZoneMap> zones;
    zones.reserve(zone_count);
    for (uint8_t i = 0; i < zone_count; ++i) {
        const auto type = static_cast<ZoneType>(recv_uint8_t());
        const uint8_t subzone_count = recv_uint8_t();

        std::vector<ServerOp::SubzoneMap> subzones;
        subzones.reserve(subzone_count);
        for (uint8_t s = 0; s < subzone_count; ++s) {
            const SubzoneID id = recv_uint8_t();
            const uint16_t width = recv_uint16_t();
            const uint16_t height = recv_uint16_t();
            subzones.emplace_back(id, width, height,
                                  recv_layers(static_cast<size_t>(width) * height));
        }
        zones.emplace_back(type, std::move(subzones));
    }
    return ServerOp::WorldMapDTO(std::move(zones));
}

PlayersOnMapDTO ClientProtocol::recv_players_on_map() {
    const uint8_t count = recv_uint8_t();

    std::vector<PlayerOnMap> players;
    players.reserve(count);
    for (uint8_t i = 0; i < count; ++i) {
        const EntityID entity = recv_uint16_t();
        std::string name;
        recv_string(name);
        const auto zone = static_cast<ZoneType>(recv_uint8_t());
        const SubzoneID subzone = recv_uint8_t();
        const float x_position = recv_position();
        const float y_position = recv_position();
        players.emplace_back(entity, name, zone, subzone, x_position, y_position);
    }
    return PlayersOnMapDTO(std::move(players));
}

void ClientProtocol::write_request(const MoveDTO& move) {
    send_operation(ClientOp::GameOperations::MOVE);
    send_uint8_t(static_cast<uint8_t>(move.direction));
}

void ClientProtocol::write_request(const UseItemDTO& use) {
    send_operation(ClientOp::GameOperations::USE_ITEM);
    send_uint8_t(use.slot);
    send_uint16_t(use.x_tile_position);
    send_uint16_t(use.y_tile_position);
}

void ClientProtocol::write_request(const InteractTileDTO& interact) {
    send_operation(ClientOp::GameOperations::INTERACT_TILE);
    send_uint16_t(interact.x_tile_position);
    send_uint16_t(interact.y_tile_position);
}

void ClientProtocol::write_request(const InteractEntityDTO& interact) {
    send_operation(ClientOp::GameOperations::INTERACT_ENTITY);
    send_uint16_t(interact.entity);
}

void ClientProtocol::write_request(const SwapSlotsDTO& swap) {
    send_operation(ClientOp::GameOperations::SWAP_SLOTS);
    send_uint8_t(swap.sloat_a);
    send_uint8_t(swap.sloat_b);
}

void ClientProtocol::write_request(const ChestTransferDTO& transfer) {
    send_operation(ClientOp::GameOperations::CHEST_TRANSFER);
    send_uint16_t(transfer.x_tile_position);
    send_uint16_t(transfer.y_tile_position);
    send_uint8_t(transfer.is_from_chest ? 1 : 0);
    send_uint8_t(transfer.slot);
    send_uint8_t(transfer.amount);
}

void ClientProtocol::write_request(const SendChatDTO& chat) {
    send_operation(ClientOp::GameOperations::SEND_CHAT);
    send_uint8_t(static_cast<uint8_t>(chat.kind));
    if (chat.kind == KindMessage::PRIVATE || chat.kind == KindMessage::NPC_COMMAND) {
        send_string(chat.recipient.value_or(""));
    }
    send_string(chat.text);
}

void ClientProtocol::write_request(const GiveGiftDTO& gift) {
    send_operation(ClientOp::GameOperations::GIVE_GIFT);
    send_uint8_t(gift.slot_idx);
    send_uint16_t(gift.amount);
    send_uint16_t(gift.entity);
}

void ClientProtocol::write_request(const AnswerGiftDTO& answer) {
    send_operation(ClientOp::GameOperations::ANSWER_GIFT);
    send_uint16_t(answer.gift_id);
    send_uint8_t(static_cast<uint8_t>(answer.answer));
}

void ClientProtocol::write_request(const DayOkDTO& /* day_ok */) {
    send_operation(ClientOp::GameOperations::DAY_OK);
}

void ClientProtocol::write_request(const DonateItemDTO& donation) {
    send_operation(ClientOp::GameOperations::DONATE_ITEM);
    send_uint8_t(donation.slot);
    send_uint8_t(donation.amount);
}

void ClientProtocol::write_request(const DonateCoinsDTO& donation) {
    send_operation(ClientOp::GameOperations::DONATE_COINS);
    send_uint32_t(donation.amount);
}

void ClientProtocol::write_request(const ClientOp::WorldMapDTO& map) {
    send_operation(ClientOp::GameOperations::WORLD_MAP);
    send_uint8_t(map.subscribe ? 1 : 0);
}

void ClientProtocol::write_request(const ClientOp::MultiplayerCodeDTO& /* code */) {
    send_operation(ClientOp::GameOperations::REQUEST_MULTIPLAYER_CODE);
}

void ClientProtocol::write_request(const LeaveGameDTO& /* leave */) {
    send_operation(ClientOp::GameOperations::LEAVE_GAME);
}

void ClientProtocol::write_request(const std::monostate& /* empty */) {
    throw std::logic_error("Se intentó enviar un pedido vacío");
}
