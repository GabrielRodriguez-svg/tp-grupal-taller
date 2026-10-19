#ifndef __SERVER_H__
#define __SERVER_H__


#include <string>

#include "../common/input.h"
#include "../common/printer.h"
#include "../common/queue.h"

#include "acceptor.h"
#include "server_protocol.h"


class Server {
private:
    Input input;
    Printer printer;
    ServerProtocol protocol;
    Queue<Request> receiver;  // queue compartida por todos los clientes, es la que recibe todos los
                              // mensajes

    Acceptor acceptor;


public:
    explicit Server(const std::string& port);

    void run();

    Server(const Server&) = delete;
    Server& operator=(const Server&) = delete;

    Server(Server&&) = delete;
    Server& operator=(Server&&) = delete;

    ~Server() = default;
};

#endif  // __SERVER_H__
