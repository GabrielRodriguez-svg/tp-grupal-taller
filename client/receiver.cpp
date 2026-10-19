#include "receiver.h"

Receiver::Receiver(ClientProtocol& protocol, Queue<Snapshot>& queue):
        protocol(protocol), queue(queue) {}

void Receiver::run() {
    while (should_keep_running()) {
        try {
            auto snap = protocol.recv_snapshot();
            queue.push(snap);  // se pushea a la queue de snapshot y lo procese el connection
        } catch (const SocketClosedError& se) {  // el servidor se cerró o cerro el cliente
            stop();
            queue.close();
        } catch (...) {  // luego ver bien que hacer para cualquier error
            queue.close();
        }
    }
}
