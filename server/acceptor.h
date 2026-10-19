#ifndef __ACCEPTOR_H__
#define __ACCEPTOR_H__

#include <list>

#include "../common/queue.h"
#include "../common/request.h"
#include "../common/socket.h"
#include "../common/thread.h"

#include "client_handler.h"
#include "server_protocol.h"

class Acceptor: public Thread {
private:
    std::list<ClientHandler*> clients;
    Socket skt;
    Queue<Request>& receiver;

    void reap();

public:
    Acceptor(Socket&& skt, Queue<Request>& receiver);

    void run() override;

    ~Acceptor() override;
};

#endif  // __ACCEPTOR_H__
