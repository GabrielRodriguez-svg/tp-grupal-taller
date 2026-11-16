#include "net/connection.h"

#include <optional>

Connection::Connection(Socket&& skt):
        protocol(std::move(skt)),
        queueReceiver(),
        queueSender(),
        receiver(protocol, queueReceiver),
        sender(protocol, queueSender),
        started(false) {}
void Connection::process(const Request& rqst) { queueSender.push(rqst); }

void Connection::start() {
    receiver.start();
    sender.start();
    started = true;
}

void Connection::stop() { shutdown(); }

std::optional<Snapshot> Connection::recv_snapshot() {
    Snapshot snap;
    auto is_received = queueReceiver.try_pop(snap);
    if (!is_received) {
        return std::nullopt;
    }
    return snap;
}

void Connection::shutdown() {
    if (!started) {
        return;
    }
    protocol.close();
    receiver.join();
    sender.join();
    started = false;
}

Connection::~Connection() { shutdown(); }
