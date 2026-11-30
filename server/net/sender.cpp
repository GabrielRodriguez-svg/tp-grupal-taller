#include "sender.h"

#include <exception>
#include <iostream>
#include <ostream>
#include <stdexcept>
#include <variant>

#include "common/queue.h"
#include "common/socket_closed_error.h"
#include "server/net/server_message_serializer.h"
#include "server/net/server_protocol.h"

Sender::Sender(ServerProtocol& protocol, ClientQueue client_queue):
        protocol(protocol), client_queue(client_queue) {}


void Sender::run() {
    ServerMessageSerializer serializer(protocol);

    while (should_keep_running()) {
        try {
            auto msg = client_queue->pop();       // bloqueado hasta que reciba estados
            std::visit(serializer, msg.message);  // manda el mensaje por el serializer con el visit

        } catch (const ClosedQueue& cq) {  // nos cerraron la queue (probablemente el handler)
            stop();
            break;
        } catch (const SocketClosedError& se) {
            // no se pudo enviar, es porque el cliente se desconectó del server
            stop();
            break;
        } catch (const std::exception& e) {
            std::cout << e.what() << std::endl;
        }
    }
    close_client_queue();
}

void Sender::close_client_queue() {
    if (client_queue) {
        try {
            client_queue->close();
        } catch (const std::runtime_error&) {}

        // liberamos la queue
        client_queue.reset();
    }
}

Sender::~Sender() { stop(); }
