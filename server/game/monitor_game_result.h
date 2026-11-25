#ifndef __MONITOR_GAME_RESULT_H__
#define __MONITOR_GAME_RESULT_H__

#include <memory>

#include "../../common/constants.h"
#include "../../common/protocol/lobby/lobby_protocol.h"
#include "../../common/queue.h"
#include "common/protocol/game/client_to_server/client_msg.h"

using GameQueue = std::shared_ptr<Queue<ClientMessage>>;

struct GameResult {
    LobbyStatus status;
    GameID game_id = 0;
    GameQueue game_queue = nullptr;
};

#endif  // __MONITOR_GAME_RESULT
