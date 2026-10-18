#include "sender.h"


void Sender::run() {
    while (should_keep_running()) {
        auto rqst = queue.pop();  // for sending
        protocol.send_request(rqst);
    }
}
