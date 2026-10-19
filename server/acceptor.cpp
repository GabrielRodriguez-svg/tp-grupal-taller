#include "acceptor.h"

#include <utility>

#include "../common/liberror.h"

#include "server_protocol.h"

Acceptor::Acceptor(Socket&& skt, Queue<Request>& receiver):
        skt(std::move(skt)), receiver(receiver) {}


void Acceptor::run() {
    while (should_keep_running()) {
        try {
            auto peer = skt.accept();
            auto* c = new ClientHandler(std::move(peer));
            reap();
            clients.push_back(c);
            c->start();
        } catch (const LibError& e) {
            stop();
        }
    }
}
