#ifndef __GAMES_MONITOR_H__
#define __GAMES_MONITOR_H__

#include <map>
#include <memory>
#include <mutex>
#include <utility>
#include <vector>

#include "../../common/game_id.h"
#include "../../common/game_requirements.h"
#include "../../common/queue.h"
#include "../commands/command.h"

#include "game.h"
#include "game_info.h"
#include "map_catalog.h"

using GameQueue = std::shared_ptr<Queue<std::shared_ptr<Command>>>;
using Games = std::map<GameID, std::unique_ptr<Game>>;
using ClientQueue = std::shared_ptr<Queue<Snapshot>>;
using InfoGames = std::vector<GameInfo>;

class GamesMonitor {
private:
    const MapCatalog& catalog;
    mutable std::mutex mutex;
    Games games;

public:
    explicit GamesMonitor(Games&& games);

    explicit GamesMonitor(const MapCatalog& catalog);

    std::optional<GameQueue> create_and_join(const PlayerID& id, ClientQueue client_queue,
                                             const GameRequirements& req);

    std::optional<GameQueue> join(const PlayerID& p_id, ClientQueue client_queue,
                                  const GameID& g_id);

    InfoGames list() const;
};

#endif  // __GAMES_MONITOR_H__
