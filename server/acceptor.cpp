#include "acceptor.h"

#include <memory>
#include <utility>

#include <sys/socket.h>

#include "../common/liberror.h"

#include "client_handler.h"
#include "command_factory.h"
#include "games_monitor.h"

Acceptor::Acceptor(Socket&& skt, GamesMonitor& monitor, CommandFactory& factory):
        skt(std::move(skt)), monitor(monitor), factory(factory) {}


void Acceptor::reap() {
    clients.remove_if([](const auto& c) { return c->is_dead(); });
}

void Acceptor::close() {
    skt.shutdown(SHUT_RDWR);
    skt.close();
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
            auto c = std::make_unique<ClientHandler>(std::move(peer), monitor, factory);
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
