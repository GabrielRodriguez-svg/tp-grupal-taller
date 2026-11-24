#ifndef CLIENT_GAME_STATE_H_
#define CLIENT_GAME_STATE_H_

#include <optional>

#include "common/protocol/game/server_to_client/server_msg.h"
#include "game/player_status.h"
#include "game/zone_renderer.h"

/*
    Lo que el cliente sabe del mundo según el servidor. Se actualiza aplicando cada mensaje
    recibido; el juego solo lo consulta para dibujar.
*/
class GameState {
private:
    static constexpr int BODY_HALF_SIZE = ZoneRenderer::TILE_SIZE / 6;

    std::optional<ZoneRenderer> current_zone;
    // TODO(server): provisorio, la posición real vendrá de ENTITY_ADDED y SNAPSHOT.
    int player_pos_x;
    int player_pos_y;
    int feet_offset_y;
    PlayerStatus player_status;

    void handle(const ServerOp::ZoneInfoDTO& info);
    void handle(const ServerOp::ZoneStateDTO& state);
    bool is_free(int center_x, int center_y) const;

public:
    explicit GameState(int feet_offset);

    void apply(const ServerOp::ServerMessage& message);
    void move_player(int dx, int dy);
    const std::optional<ZoneRenderer>& zone() const;
    int player_x() const;
    int player_y() const;
    const PlayerStatus& status() const;
};

#endif  // CLIENT_GAME_STATE_H_
