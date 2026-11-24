#include "game/game_state.h"

#include <algorithm>
#include <variant>

GameState::GameState(int feet_offset):
        current_zone(),
        player_pos_x(0),
        player_pos_y(0),
        feet_offset_y(feet_offset),
        player_status(),
        last_clock_update(Clock::now()),
        clock_pending(0) {}

void GameState::apply(const ServerOp::ServerMessage& message) {
    std::visit([this](const auto& content) { handle(content); }, message.message);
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

void GameState::tick_clock() {
    const Clock::time_point now = Clock::now();
    clock_pending += std::chrono::duration_cast<std::chrono::milliseconds>(now - last_clock_update);
    last_clock_update = now;

    const int elapsed_minutes = static_cast<int>(clock_pending / MINUTE_DURATION);
    clock_pending %= MINUTE_DURATION;

    player_status.minutes += elapsed_minutes;
    if (player_status.minutes >= DAY_LENGTH_MINUTES) {
        ++player_status.day;
        player_status.minutes -= DAY_LENGTH_MINUTES;
    }
}

// private methods

void GameState::handle(const ServerOp::ZoneInfoDTO& info) {
    current_zone.emplace(info);
    // TODO(server): la posición inicial vendrá de ENTITY_ADDED; por ahora, el centro de la zona.
    player_pos_x = current_zone->pixel_width() / 2;
    player_pos_y = current_zone->pixel_height() / 2;
}

void GameState::handle(const ServerOp::ZoneStateDTO&) {
    // TODO(server): plantas, decoraciones y cofres se dibujan cuando haya sprites.
}
