#include "net/sender.h"

#include <exception>
#include <iostream>

Sender::Sender(ClientProtocol& protocol, Queue<Request>& queue): protocol(protocol), queue(queue) {}

void Sender::run() {
    try {
        while (should_keep_running()) {
            protocol.send_request(queue.pop());
        }
    } catch (const ClosedQueue&) {
        // Connection cerro la cola de requests: es el cierre normal
    } catch (const SocketClosedError&) {
        // el servidor corto la conexion
    } catch (const std::exception& e) {
        std::cerr << "Sender: " << e.what() << '\n';
    }
}
