#include "server_link.h"

#include <utility>

ServerLink::ServerLink(): host(), port(), connection() {}

void ServerLink::connect(std::string new_host, std::string new_port) {
    close();
    host = std::move(new_host);
    port = std::move(new_port);
    connection = std::make_unique<Connection>(Socket(host.c_str(), port.c_str()));
}

void ServerLink::reconnect() { connect(host, port); }

void ServerLink::close() { connection.reset(); }

bool ServerLink::is_connected() const { return connection != nullptr; }

Connection* ServerLink::get() const { return connection.get(); }
