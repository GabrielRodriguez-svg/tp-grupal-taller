#ifndef CLIENT_NET_SERVER_LINK_H_
#define CLIENT_NET_SERVER_LINK_H_

#include <memory>
#include <string>

#include "net/connection.h"

/*
    Clase dueña de la conexión con el servidor. `connect()` y `reconnect()` son bloqueantes, se
   ejecutan dentro de un `AsyncRunner`.
*/
class ServerLink {
private:
    std::string host;
    std::string port;
    std::unique_ptr<Connection> connection;

public:
    ServerLink();

    void connect(std::string new_host, std::string new_port);
    void reconnect();
    void close();
    bool is_connected() const;
    Connection* get() const;

    ServerLink(const ServerLink&) = delete;
    ServerLink& operator=(const ServerLink&) = delete;
};

#endif  // CLIENT_NET_SERVER_LINK_H_
