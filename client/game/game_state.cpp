#include "game/game_state.h"

#include <algorithm>
#include <variant>

GameState::GameState(): current_zone(), player_pos_x(0), player_pos_y(0) {}

void GameState::apply(const ServerOp::ServerMessage& message) {
    std::visit([this](const auto& content) { handle(content); }, message.message);
}

void GameState::move_player(int dx, int dy) {
    if (!current_zone) {
        return;
    }
    player_pos_x = std::clamp(player_pos_x + dx, 0, current_zone->pixel_width());
    player_pos_y = std::clamp(player_pos_y + dy, 0, current_zone->pixel_height());
}

const std::optional<ZoneRenderer>& GameState::zone() const { return current_zone; }

int GameState::player_x() const { return player_pos_x; }

int GameState::player_y() const { return player_pos_y; }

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
