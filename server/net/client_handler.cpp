#include "client_handler.h"

ClientHandler::ClientHandler(Socket&& skt, MapCatalog& catalog, GamesMonitor& monitor,
                             CommandFactory& factory):
        protocol(std::move(skt)),
        client_queue(std::make_shared<Queue<Snapshot>>()),
        receiver(protocol, catalog, monitor, factory, client_queue),
        sender(protocol, client_queue) {}


void ClientHandler::start() {
    receiver.start();
    sender.start();
}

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
        protocol.close();  // cerramos el skt, si ya estaba cerrado no hacemos nada
    } catch (...) {}
    try {
        client_queue->close();  // cerramos la queue, si ya estaba cerrada no hacemos nada
    } catch (const ClosedQueue& cq) {}
}

bool ClientHandler::is_dead() {  // está muerto si el sender y receiver lo están
    return !receiver.is_alive() && !sender.is_alive();
}

ClientHandler::~ClientHandler() {
    kill();  // intenta cerrar el socket si no lo está y cerrar la queue
    join();
}
