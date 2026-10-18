#include "sender.h"

void Sender::run() {
    while (should_keep_running()) {
        auto snp = queue.pop();
        protocol.send_snapshot(snp);
    }
}
