#ifndef __RECEIVER_H__
#define __RECEIVER_H__

#include <memory>

#include "../../common/queue.h"
#include "../../common/snapshot.h"
#include "../../common/thread.h"
#include "../commands/command.h"
#include "../commands/command_factory.h"
#include "../game/games_monitor.h"

#include "server_protocol.h"

using GameQueue = std::shared_ptr<Queue<std::shared_ptr<Command>>>;
using ClientQueue = std::shared_ptr<Queue<Snapshot>>;

class Receiver: public Thread {
private:
    ServerProtocol& protocol;  // por referencia
    GamesMonitor& monitor;

    GameQueue game_queue;  // esta queue se conecta/crea una vez se haya unido a una partida
    ClientQueue client_queue;

    bool joined;

    // booleano que indica si el receiver ya se conectó con un game loop correspondiente
    bool is_joined() const;

    void leave_game();

    void send_if_i_am_not_joined(const Request& rqst);

    void send_if_i_am_joined(const Request& rqst);

    void close_client_queue();

    void send_disconnect();

public:
    Receiver(ServerProtocol& protocol, const GamesMonitor& monitor, const CommandFactory& factory,
             ClientQueue client_queue);

    void run() override;

    ~Receiver() override;
};

#endif  // __RECEIVER_H__
