#include "game/game_state.h"

#include <variant>

GameState::GameState(int feet_offset):
        current_zone(),
        player_pos_x(0),
        player_pos_y(0),
        feet_offset_y(feet_offset),
        player_status() {}

void GameState::apply(const ServerOp::ServerMessage& message) {
    std::visit([this](const auto& content) { handle(content); }, message.message);
}

void GameState::move_player(int dx, int dy) {
    if (!current_zone) {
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

int GameState::player_x() const { return player_pos_x; }

int GameState::player_y() const { return player_pos_y; }

const PlayerStatus& GameState::status() const { return player_status; }

void GameState::select_slot(int slot) {
    if (slot < 0 || slot >= PlayerStatus::SLOT_COUNT) {
        return;
    }
    player_status.selected_slot = slot;
}

// private methods

void GameState::handle(const ZoneInfoDTO& info) {
    current_zone.emplace(info);
    // TODO(server): la posición inicial vendrá de ENTITY_ADDED; por ahora, el centro de la zona.
    player_pos_x = current_zone->pixel_width() / 2;
    player_pos_y = current_zone->pixel_height() / 2;
}

void GameState::handle(const ZoneStateDTO&) {
    // TODO(server): plantas, decoraciones y cofres se dibujan cuando haya sprites.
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

bool GameState::is_free(int center_x, int center_y) const {
    const int feet_y = center_y + feet_offset_y;
    const int left = center_x - BODY_HALF_SIZE;
    const int right = center_x + BODY_HALF_SIZE;
    const int top = feet_y - BODY_HALF_SIZE;
    const int bottom = feet_y + BODY_HALF_SIZE;

    return !current_zone->is_blocked(left, top) && !current_zone->is_blocked(right, top) &&
           !current_zone->is_blocked(left, bottom) && !current_zone->is_blocked(right, bottom);
}
