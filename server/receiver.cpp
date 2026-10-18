#include "receiver.h"

void Receiver::run() {
    while (should_keep_running()) {
        auto rqst = protocol.recv_request();
        queue.push(rqst);
    }
}
