#include "acceptor.h"

Acceptor::Acceptor(Socket&& skt, MapCatalog& catalog, GamesMonitor& monitor,
                   CommandFactory& factory):
        skt(std::move(skt)), catalog(catalog), monitor(monitor), factory(factory) {}


void Acceptor::reap() {
    clients.remove_if([](const std::unique_ptr<ClientHandler>& c) { return c->is_dead(); });
}

void Acceptor::close() {
    try {
        skt.shutdown(SHUT_RDWR);
        skt.close();
    } catch (...) {}
}

void Acceptor::clear() {
    for (auto& client: clients) {
        client->kill();
    }
}


void Acceptor::run() {
    while (should_keep_running()) {
        try {
            auto peer = skt.accept();
            auto c = std::make_unique<ClientHandler>(std::move(peer), catalog, monitor, factory);
            reap();
            clients.push_back(std::move(c));
            clients.back()->start();
        } catch (const LibError& e) {
            stop();
        }
    }
}

Acceptor::~Acceptor() {
    stop();
    close();
    join();
    clear();
}
