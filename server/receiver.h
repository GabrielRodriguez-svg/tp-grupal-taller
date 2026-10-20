#ifndef __RECEIVER_H__
#define __RECEIVER_H__

#include <memory>

#include "../common/queue.h"
#include "../common/snapshot.h"
#include "../common/thread.h"

#include "command.h"
#include "command_factory.h"
#include "games_monitor.h"
#include "server_protocol.h"

using GameQueue = std::shared_ptr<Queue<std::unique_ptr<Command>>>;
using ClientQueue = std::shared_ptr<Queue<Snapshot>>;

class Receiver: public Thread {
private:
    ServerProtocol& protocol;  // por referencia
    GamesMonitor& monitor;
    CommandFactory& factory;

    GameQueue queue;  // esta queue se conecta/crea una vez se haya unido a una partida
    ClientQueue& client_queue;

    bool joined;

    // booleano que indica si el receiver ya se conectó con un game loop correspondiente
    bool is_joined();

public:
    Receiver(ServerProtocol& protocol, GamesMonitor& monitor, CommandFactory& factory,
             ClientQueue& client_queue);

    void run() override;
};

#endif  // __RECEIVER_H__
