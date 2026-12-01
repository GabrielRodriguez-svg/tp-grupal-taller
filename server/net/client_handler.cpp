#include "client_handler.h"

#include <memory>
#include <stdexcept>
#include <utility>

#include "common/protocol/game/server_to_client/server_msg.h"
#include "common/queue.h"
#include "common/socket.h"
#include "server/game/games_monitor.h"
#include "server/game/map_catalog.h"

ClientHandler::ClientHandler(Socket&& skt, MapCatalog& catalog, GamesMonitor& monitor):
        protocol(std::move(skt)),
        client_queue(std::make_shared<Queue<ServerMessage>>()),
        sender(protocol, client_queue),
        receiver(protocol, catalog, monitor, client_queue, sender) {}


void ClientHandler::start() { receiver.start(); }

void ClientHandler::join() {
    try {
        receiver.join();
    } catch (...) {}

    try {
        sender.join();
    } catch (...) {}
}

void ClientHandler::kill() {
    try {
        protocol.shutdown();
    } catch (...) {}
    try {
        protocol.close();  // cerramos el skt, si ya estaba cerrado no hacemos nada
    } catch (...) {}
    try {
        client_queue->close();  // cerramos la queue, si ya estaba cerrada no hacemos nada
    } catch (const std::runtime_error&) {}
}

bool ClientHandler::is_dead() {  // está muerto si el sender y receiver lo están
    return !receiver.is_alive() && !sender.is_alive();
}

ClientHandler::~ClientHandler() {
    kill();  // intenta cerrar el socket si no lo está y cerrar la queue
    join();
}
