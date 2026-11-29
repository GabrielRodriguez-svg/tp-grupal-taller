#include "game/game_state.h"

#include <algorithm>
#include <cmath>
#include <cstddef>
#include <variant>
#include <vector>

#include "game/tile_status.h"

GameState::GameState(int feet_offset):
        current_zone(),
        entities(),
        own_id(),
        player_pos_x(0),
        player_pos_y(0),
        feet_offset_y(feet_offset),
        player_status(),
        player_inventory(),
        code() {}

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

std::optional<EntityID> GameState::entity_at(int pixel_x, int pixel_y) const {
    std::optional<EntityID> nearest;
    int nearest_distance = PICK_RADIUS * PICK_RADIUS;

    for (const auto& entry: entities) {
        const AllEntityInfo& entity = entry.second;

        if (entity.kind != EntityKind::NPC && entity.kind != EntityKind::ANIMAL) {
            continue;
        }

        const int dx = to_pixels(entity.x_position + 0.5f) - pixel_x;
        const int dy = to_pixels(entity.y_position + 0.5f) - pixel_y;
        const int distance = dx * dx + dy * dy;
        if (distance <= nearest_distance) {
            nearest = entity.entity;
            nearest_distance = distance;
        }
    }
    return nearest;
}

std::optional<EntityID> GameState::player_at(int pixel_x, int pixel_y) const {
    std::optional<EntityID> nearest;
    int nearest_distance = PICK_RADIUS * PICK_RADIUS;
    for (const auto& entry: entities) {
        const AllEntityInfo& entity = entry.second;
        if (entity.kind != EntityKind::PLAYER || entity.entity == own_id) {
            continue;
        }
        const int dx = to_pixels(entity.x_position) - pixel_x;
        const int dy = to_pixels(entity.y_position) - pixel_y;
        const int distance = dx * dx + dy * dy;
        if (distance <= nearest_distance) {
            nearest = entity.entity;
            nearest_distance = distance;
        }
    }
    return nearest;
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

const Inventory& GameState::inventory() const { return player_inventory; }

const std::optional<std::string>& GameState::multiplayer_code() const { return code; }

void GameState::select_slot(int slot) { player_inventory.select(slot); }

const std::optional<DayEndedReason>& GameState::day_ended() const { return day_end_reason; }

const DayOkProgressDTO& GameState::day_ok_progress() const { return day_progress; }

const std::map<std::pair<uint16_t, uint16_t>, TileRuntimeInfo>& GameState::dynamic_tiles() const {
    return runtime_tiles;
}

const GiftOfferDTO* GameState::pending_gift() const {
    if (pending_gifts.empty()) {
        return nullptr;
    }
    return &pending_gifts.front();
}

void GameState::discard_pending_gift() {
    if (!pending_gifts.empty()) {
        pending_gifts.pop_front();
    }
}

// private methods

void GameState::handle(const WelcomeDTO& welcome) { own_id = welcome.entity; }

void GameState::handle(const ZoneInfoDTO& info) {
    current_zone.emplace(info);
    entities.clear();
    player_pos_x = current_zone->pixel_width() / 2;
    player_pos_y = current_zone->pixel_height() / 2;
}

void GameState::handle(const ZoneStateDTO& status) {
    runtime_tiles.clear();
    for (const TileRuntimeInfo& tile: status.tiles) {
        store_tile(tile);
    }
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

void GameState::handle(const InventoryDTO& inventory) { player_inventory.update(inventory); }

void GameState::handle(const DayEndedDTO& ended) {
    day_end_reason = ended.reason;
    day_progress = DayOkProgressDTO{0, 0};
}

void GameState::handle(const DayOkProgressDTO& progress) { day_progress = progress; }

void GameState::handle(const TilesChangedDTO& msg) {
    for (const TileRuntimeInfo& tile: msg.all_tiles_changed) {
        store_tile(tile);
    }
}

void GameState::handle(const GiftOfferDTO& offer) { pending_gifts.push_back(offer); }

void GameState::handle(const GiftResultDTO& result) {
    pending_gifts.erase(std::remove_if(pending_gifts.begin(), pending_gifts.end(),
                                       [&result](const GiftOfferDTO& offer) {
                                           return offer.gift_id == result.gift_id;
                                       }),
                        pending_gifts.end());
}

void GameState::handle(const CenterStateDTO& center) {
    for (const auto& set: center.all_sets) {
        center_sets[set.first] = set.second;
    }
}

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

void GameState::store_tile(const TileRuntimeInfo& tile) {
    const std::pair<uint16_t, uint16_t> position(tile.x_tile_position, tile.y_tile_position);
    if (tile.type == ContentType::NONE && !TileStatus(tile.flags).any()) {
        runtime_tiles.erase(position);
    } else {
        runtime_tiles[position] = tile;
    }
}

bool GameState::is_set_completed(SetType set) const {
    const auto found = center_sets.find(set);
    return found != center_sets.end() && found->second;
}
