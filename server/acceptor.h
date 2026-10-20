#ifndef __ACCEPTOR_H__
#define __ACCEPTOR_H__

#include <list>
#include <memory>

#include "../common/queue.h"
#include "../common/request.h"
#include "../common/socket.h"
#include "../common/thread.h"

#include "client_handler.h"
#include "command_factory.h"
#include "games_monitor.h"
#include "server_protocol.h"

class Acceptor: public Thread {
private:
    std::list<std::unique_ptr<ClientHandler>> clients;
    Socket skt;
    GamesMonitor& monitor;
    CommandFactory& factory;

    // borra los handlers de los clientes que estén vivos.
    void reap();

    // cierra el socket del acceptor
    void close();

    // borra todos los handlers de los clientes, estén vivos o muertos
    void clear();

public:
    Acceptor(Socket&& skt, GamesMonitor& monitor, CommandFactory& factory);

    void run() override;

    ~Acceptor() override;
};

#endif  // __ACCEPTOR_H__
