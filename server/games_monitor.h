#ifndef __GAMES_MONITOR_H__
#define __GAMES_MONITOR_H__

#include <memory>

#include "../common/queue.h"

#include "command.h"

using GameQueue = std::shared_ptr<Queue<std::unique_ptr<Command>>>;

class GamesMonitor {
private:
public:
    // Aca también se les pasa el puntero de la Queue del lado del cliente
    GameQueue& create_and_join();

    GameQueue& join();
};

#endif  // __GAMES_MONITOR_H__
