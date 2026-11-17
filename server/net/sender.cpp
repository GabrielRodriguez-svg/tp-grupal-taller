#include "sender.h"

Sender::Sender(ServerProtocol& protocol, ClientQueue client_queue):
        protocol(protocol), client_queue(client_queue) {}


void Sender::run() {
    while (should_keep_running()) {
        try {
            // auto snp = client_queue->pop();  // bloqueado hasta que reciba estados
            // protocol.send_snapshot(snp);     // puede fallar si el socket estaba cerrado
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
        } catch (const ClosedQueue& cq) {}

        client_queue.reset();
    }
}

Sender::~Sender() { stop(); }
