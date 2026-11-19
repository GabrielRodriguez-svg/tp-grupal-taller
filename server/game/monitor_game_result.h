#ifndef __MONITOR_GAME_RESULT_H__
#define __MONITOR_GAME_RESULT_H__

#include <memory>

#include "../../common/constants.h"
#include "../../common/protocol/lobby/lobby_protocol.h"
#include "../../common/queue.h"
#include "../commands/command.h"

using GameQueue = std::shared_ptr<Queue<std::shared_ptr<Command>>>;

struct GameResult {
    LobbyStatus status;
    GameID game_id = 0;
    GameQueue game_queue = nullptr;
};

#endif  // __MONITOR_GAME_RESULT
