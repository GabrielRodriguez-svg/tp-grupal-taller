#ifndef __CLIENT_HANDLER_H__
#define __CLIENT_HANDLER_H__

#include <memory>
#include <utility>

#include "../commands/command_factory.h"
#include "../game/games_monitor.h"

#include "receiver.h"
#include "sender.h"
#include "server_protocol.h"

using ClientQueue = std::shared_ptr<Queue<Snapshot>>;

class ClientHandler {
private:
    ServerProtocol protocol;

    ClientQueue client_queue;
    Receiver receiver;
    Sender sender;

    void join();

public:
    explicit ClientHandler(Socket&& skt, MapCatalog& catalog, GamesMonitor& monitor,
                           CommandFactory& factory);

    // cierra el socket usado
    void kill();

    // empieza los hilos receiver y sender
    void start();

    bool is_dead();

    ~ClientHandler();
};

#endif  // __CLIENT_HANDLER_H__
