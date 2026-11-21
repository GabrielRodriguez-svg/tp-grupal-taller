#include "net/sender.h"

#include <exception>
#include <iostream>

Sender::Sender(ClientProtocol& protocol, Queue<ClientRequest>& queue):
        protocol(protocol), queue(queue) {}

void Sender::run() {
    try {
        while (should_keep_running()) {
            protocol.send_request(queue.pop());
        }
    } catch (const ClosedQueue&) {
    } catch (const SocketClosedError&) {
    } catch (const std::exception& e) {
        std::cerr << "Sender: " << e.what() << '\n';
    }
}
