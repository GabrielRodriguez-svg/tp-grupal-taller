#include "sender.h"

Sender::Sender(ClientProtocol& protocol, Queue<Request>& queue): protocol(protocol), queue(queue) {}

void Sender::run() {
    while (should_keep_running()) {
        try {
            auto rqst = queue.pop();  // for sending, se queda bloqueado esperando
            protocol.send_request(rqst);
        } catch (const SocketClosedError& se) {
            stop();
            queue.close();
        }
    }
}
