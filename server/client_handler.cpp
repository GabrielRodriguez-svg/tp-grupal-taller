#include "client_handler.h"

#include <memory>

#include "command_factory.h"
#include "receiver.h"
#include "sender.h"
#include "server_protocol.h"

ClientHandler::ClientHandler(Socket&& skt, GamesMonitor& monitor, CommandFactory& factory):
        protocol(std::move(skt)),
        client_queue(std::make_shared<Queue<Snapshot>>()),
        receiver(protocol, monitor, factory, client_queue),
        sender(protocol, client_queue) {}
