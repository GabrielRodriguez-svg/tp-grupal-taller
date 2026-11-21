#ifndef __GAMES_MONITOR_H__
#define __GAMES_MONITOR_H__

#include <cstdint>
#include <map>
#include <memory>
#include <mutex>
#include <string>
#include <utility>
#include <vector>

#include "../../common/constants.h"
#include "../../common/protocol/game/game_info.h"
#include "../../common/protocol/lobby/lobby_protocol.h"
#include "../../common/queue.h"
#include "../commands/command.h"
#include "entity/player/appearance.h"

#include "game.h"
#include "game_requirements.h"
#include "game_result.h"
#include "map_catalog.h"
#include "monitor_game_result.h"

using Games = std::map<GameID, std::unique_ptr<Game>>;
using ClientQueue = std::shared_ptr<Queue<ServerOp::ServerMessage>>;
using InfoGames = std::vector<GameInfo>;

class GamesMonitor {
private:
    std::map<AddPlayerResult, LobbyStatus> result_add_player_translation;
    std::map<ReconnectPlayerResult, LobbyStatus> result_reconnect_player_translation;

    const MapCatalog& catalog;
    mutable std::mutex mutex;
    Games games;
    GameID next_game_id = 1;

    bool is_valid_appearance(const Appearance& appear) const;

    LobbyStatus is_valid_data_create(const CreateRequirements& req) const;

    LobbyStatus is_valid_data_join(const JoinRequirements& req) const;

public:
    explicit GamesMonitor(const MapCatalog& catalog, Games&& games);  // ya hay juegos

    explicit GamesMonitor(const MapCatalog& catalog);  // si no hay juegos que cargar

    GameResult create_and_join(ClientQueue client_queue, CreateRequirements& req);

    GameResult join(ClientQueue client_queue, JoinRequirements& req);

    GameResult resume(ClientQueue client_queue, const ResumeRequirements& req);

    InfoGames list() const;
};

#endif  // __GAMES_MONITOR_H__
