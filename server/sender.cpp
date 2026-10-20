#include "sender.h"

#include "server_protocol.h"

Sender::Sender(ServerProtocol& protocol, ClientQueue& queue): protocol(protocol), queue(queue) {}

void Sender::run() {
    while (should_keep_running()) {
        auto snp = queue->pop();
        protocol.send_snapshot(snp);
    }
}
