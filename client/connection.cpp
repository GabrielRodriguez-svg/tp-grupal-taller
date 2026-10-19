#include "connection.h"

#include <optional>

Connection::Connection(Socket&& skt):
        protocol(std::move(skt)),
        queueReceiver(),
        queueSender(),
        receiver(protocol, queueReceiver),
        sender(protocol, queueSender) {}
void Connection::process(const Request& rqst) { queueSender.push(rqst); }

void Connection::start() {
    receiver.start();
    sender.start();
}

void Connection::stop() {
    protocol.close();  // after this join the threads
    receiver.join();
    sender.join();
}

std::optional<Snapshot> Connection::recv_snapshot() {
    Snapshot snap;
    auto is_received = queueReceiver.try_pop(snap);
    if (!is_received) {
        return std::nullopt;
    }
    return snap;
}

Connection::~Connection() {
    protocol.close();
    receiver.join();
    sender.join();
}
