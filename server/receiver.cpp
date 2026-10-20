#include "receiver.h"

#include "command_factory.h"
#include "games_monitor.h"
#include "server_protocol.h"

Receiver::Receiver(ServerProtocol& protocol, GamesMonitor& monitor, CommandFactory& factory,
                   ClientQueue& client_queue):
        protocol(protocol),
        monitor(monitor),
        factory(factory),
        queue(),
        client_queue(client_queue) {
    joined = false;
}

void Receiver::run() {
    while (should_keep_running()) {
        auto rqst = protocol.recv_request();
        if (not is_joined()) {
            if (rqst.type == Type::join || rqst.type == Type::create) {
                if (rqst.type == Type::create) {
                    queue = monitor.create_and_join();
                } else {
                    queue = monitor.join();
                }
            }
            // si no estuvo unido y no es create o join ignoramos
        } else {
            // otros comandos/eventos
        }
    }
}
