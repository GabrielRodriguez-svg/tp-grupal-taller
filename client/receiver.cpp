#include "receiver.h"

void Receiver::run() {
    while (should_keep_running()) {
        auto snap = protocol.recv_snapshot();
        queue.push(snap);  // se pushea a la queue de snapshot y lo procese el clientHandler
    }
}
