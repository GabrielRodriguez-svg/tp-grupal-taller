#include "client_handler.h"

void ClientHandler::process(const Request& rqst) { queueSender.push(rqst); }

Snapshot ClientHandler::recv_snapshot() {
    Snapshot snap;
    auto is_received = queueReceiver.try_pop(snap);

    // No necesariamente se haga un loop tratando de hacer pop
    while (not is_received) {
        is_received = queueReceiver.try_pop(snap);
    }
    return snap;
}
