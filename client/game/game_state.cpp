#include "game/game_state.h"

#include <cmath>
#include <cstddef>
#include <variant>
#include <vector>

GameState::GameState(int feet_offset):
        current_zone(),
        entities(),
        own_id(),
        player_pos_x(0),
        player_pos_y(0),
        feet_offset_y(feet_offset),
        player_status(),
        code() {
    player_status.day = 3;
    player_status.minutes = 1000;
    player_status.coins = 1234;
}

int GameState::to_pixels(float tiles) {
    return static_cast<int>(std::lround(tiles * ZoneRenderer::TILE_SIZE));
}

void GameState::apply(const ServerMessage& message) {
    std::visit([this](const auto& content) { handle(content); }, message.message);
}

void GameState::move_player(int dx, int dy) {
    if (!current_zone || own_entity()) {
        return;
    }

    if (is_free(player_pos_x + dx, player_pos_y)) {
        player_pos_x += dx;
    }
    if (is_free(player_pos_x, player_pos_y + dy)) {
        player_pos_y += dy;
    }
}

const std::optional<ZoneRenderer>& GameState::zone() const { return current_zone; }

const std::unordered_map<EntityID, AllEntityInfo>& GameState::all_entities() const {
    return entities;
}

std::optional<EntityID> GameState::player_id() const { return own_id; }

int GameState::player_x() const {
    const AllEntityInfo* own = own_entity();
    return own ? to_pixels(own->x_position) : player_pos_x;
}

int GameState::player_y() const {
    const AllEntityInfo* own = own_entity();
    return own ? to_pixels(own->y_position) : player_pos_y;
}

const PlayerStatus& GameState::status() const { return player_status; }

const std::optional<std::string>& GameState::multiplayer_code() const { return code; }

void GameState::select_slot(int slot) {
    if (slot < 0 || slot >= PlayerStatus::SLOT_COUNT) {
        return;
    }
    player_status.selected_slot = slot;
}

const std::optional<DayEndedReason>& GameState::day_ended() const { return day_end_reason; }

const DayOkProgressDTO& GameState::day_ok_progress() const { return day_progress; }

// private methods

void GameState::handle(const WelcomeDTO& welcome) { own_id = welcome.entity; }

void GameState::handle(const ZoneInfoDTO& info) {
    current_zone.emplace(info);
    entities.clear();  // las entidades de la zona anterior ya no existen; own_id se conserva
    player_pos_x = current_zone->pixel_width() / 2;
    player_pos_y = current_zone->pixel_height() / 2;
}

void GameState::handle(const ZoneStateDTO&) {
    // TODO(server): plantas, decoraciones y cofres se dibujan cuando haya sprites.
}

void GameState::handle(const EntityAddedDTO& added) {
    entities.insert_or_assign(added.entity_info.entity, added.entity_info);
}

void GameState::handle(const EntityRemovedDTO& removed) { entities.erase(removed.entity); }

void GameState::handle(const SnapshotDTO& snapshot) {
    for (const BaseEntityInfo& update: snapshot.entities) {
        const auto found = entities.find(update.entity);
        if (found == entities.end()) {
            continue;
        }
        AllEntityInfo& entity = found->second;
        entity.x_position = update.x_position;
        entity.y_position = update.y_position;
        entity.direction = update.direction;
        entity.state = update.state;
        entity.flags = update.flags;
    }
}

void GameState::handle(const ClockDTO& clock) { set_clock(clock.day, clock.minutes); }

void GameState::handle(const SelfStatsDTO& stats) {
    set_stats(stats.actual_health, stats.max_health, stats.actual_energy, stats.max_energy,
              stats.actual_coins);
}

void GameState::handle(const DayStartedDTO& started) {
    set_clock(started.day, 0);
    day_end_reason.reset();
}

void GameState::handle(const ServerOp::MultiplayerCodeDTO& code_message) {
    code = code_message.code;
}

void GameState::handle(const InventoryDTO& inventory) {
    const std::vector<SlotInfo>& all_slots = inventory.all_inventory;
    for (std::size_t i = 0; i < player_status.hotbar.size(); ++i) {
        player_status.hotbar[i] =
                i < all_slots.size() ? to_hotbar_slot(all_slots[i]) : PlayerStatus::Slot{};
    }
}

void GameState::handle(const DayEndedDTO& ended) {
    day_end_reason = ended.reason;
    day_progress = DayOkProgressDTO{0, 0};
}

void GameState::handle(const DayOkProgressDTO& progress) { day_progress = progress; }

void GameState::set_clock(uint16_t day, uint16_t minutes) {
    player_status.day = day;
    player_status.minutes = minutes;
}

void GameState::set_stats(uint16_t health, uint16_t max_health, uint16_t energy,
                          uint16_t max_energy, uint32_t coins) {
    player_status.health = health;
    player_status.max_health = max_health;
    player_status.energy = energy;
    player_status.max_energy = max_energy;
    player_status.coins = coins;
}

const AllEntityInfo* GameState::own_entity() const {
    if (!own_id) {
        return nullptr;
    }
    const auto found = entities.find(*own_id);
    return found == entities.end() ? nullptr : &found->second;
}

bool GameState::is_free(int center_x, int center_y) const {
    const int feet_y = center_y + feet_offset_y;
    const int left = center_x - BODY_HALF_SIZE;
    const int right = center_x + BODY_HALF_SIZE;
    const int top = feet_y - BODY_HALF_SIZE;
    const int bottom = feet_y + BODY_HALF_SIZE;

    return !current_zone->is_blocked(left, top) && !current_zone->is_blocked(right, top) &&
           !current_zone->is_blocked(left, bottom) && !current_zone->is_blocked(right, bottom);
}

PlayerStatus::Slot GameState::to_hotbar_slot(const SlotInfo& slot) {
    if (slot.info.item_type != static_cast<uint8_t>(ItemType::TOOL)) {
        return PlayerStatus::Slot{};
    }

    switch (static_cast<ToolType>(slot.info.subtype)) {
        case ToolType::PICKAXE:
            return PlayerStatus::Slot{PlayerStatus::Icon::PICKAXE, slot.amount};
        case ToolType::SHOVEL:
            return PlayerStatus::Slot{PlayerStatus::Icon::SHOVEL, slot.amount};
        case ToolType::SWORD:
            return PlayerStatus::Slot{PlayerStatus::Icon::SWORD, slot.amount};
        case ToolType::WATERING_CAN:
            return PlayerStatus::Slot{PlayerStatus::Icon::WATERING_CAN, slot.amount};
    }
    return PlayerStatus::Slot{};
}
