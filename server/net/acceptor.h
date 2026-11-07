#ifndef __ACCEPTOR_H__
#define __ACCEPTOR_H__

#include <list>
#include <memory>
#include <utility>

#include "../../common/liberror.h"
#include "../../common/queue.h"
#include "../../common/request.h"
#include "../../common/socket.h"
#include "../../common/thread.h"
#include "../commands/command_factory.h"
#include "../game/games_monitor.h"

#include "client_handler.h"
#include "server_protocol.h"

using Handlers = std::list<std::unique_ptr<ClientHandler>>;

class Acceptor: public Thread {
private:
    Handlers clients;
    Socket skt;
    MapCatalog& catalog;
    GamesMonitor& monitor;
    CommandFactory& factory;

    // borra los handlers de los clientes que estén vivos.
    void reap();

    // cierra el socket del acceptor
    void close();

    // borra todos los handlers de los clientes, estén vivos o muertos
    void clear();

public:
    Acceptor(Socket&& skt, MapCatalog& catalog, GamesMonitor& monitor, CommandFactory& factory);

    void run() override;

    ~Acceptor() override;
};

#endif  // __ACCEPTOR_H__
