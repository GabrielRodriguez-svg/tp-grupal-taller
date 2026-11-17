#include "net/receiver.h"

#include <exception>
#include <iostream>

Receiver::Receiver(ClientProtocol& protocol, Queue<Snapshot>& queue):
        protocol(protocol), queue(queue) {}

void Receiver::run() {
    try {
        while (should_keep_running()) {
            queue.push(protocol.recv_snapshot());
        }
    } catch (const SocketClosedError&) {
    } catch (const std::exception& e) {
        std::cerr << "Receiver: " << e.what() << '\n';
    }
    queue.close();
}
