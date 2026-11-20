#include "net/connection.h"

#include <stdexcept>
#include <utility>
#include <vector>

Connection::Connection(Socket&& skt):
        snapshot_queue(),
        request_queue(),
        protocol(std::move(skt)),
        receiver(protocol, snapshot_queue),
        sender(protocol, request_queue),
        started(false) {}

void Connection::start() {
    receiver.start();
    sender.start();
    started = true;
}

void Connection::stop() { shutdown(); }

LobbyStatus Connection::create_game(const CreateRequestDTO& request, GameID& game_id) {
    require_lobby_phase();
    return protocol.create_game(request, game_id);
}

LobbyStatus Connection::resume_game(const ResumeRequestDTO& request) {
    require_lobby_phase();
    return protocol.resume_game(request);
}

std::vector<GameInfo> Connection::list_games() {
    require_lobby_phase();
    return protocol.list_games();
}

std::vector<MapInfo> Connection::list_maps() {
    require_lobby_phase();
    return protocol.list_maps();
}

LobbyStatus Connection::join_game(const JoinRequestDTO& request, GameID& game_id) {
    require_lobby_phase();
    return protocol.join_game(request, game_id);
}

LobbyStatus Connection::check_code(const std::string& code) {
    require_lobby_phase();
    return protocol.check_code(code);
}

void Connection::send_request(const Request& request) { request_queue.push(request); }

std::optional<Snapshot> Connection::recv_snapshot() {
    Snapshot snapshot;
    if (!snapshot_queue.try_pop(snapshot)) {
        return std::nullopt;
    }
    return snapshot;
}

// private methods

void Connection::shutdown() {
    if (!started) {
        return;
    }
    protocol.close();
    request_queue.close();
    receiver.join();
    sender.join();
    started = false;
}

void Connection::require_lobby_phase() const {
    if (started) {
        throw std::logic_error("Las operaciones del lobby solo se pueden usar antes de start()");
    }
}

Connection::~Connection() { shutdown(); }
