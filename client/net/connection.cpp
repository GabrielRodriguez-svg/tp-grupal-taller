#include "net/connection.h"

#include <exception>
#include <stdexcept>
#include <utility>
#include <vector>

Connection::Connection(Socket&& skt):
        message_queue(),
        request_queue(),
        protocol(std::move(skt)),
        receiver(protocol, message_queue),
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

std::vector<GameEntry> Connection::list_games() {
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

void Connection::send_request(const ClientRequest& request) { request_queue.push(request); }

std::optional<ServerMessage> Connection::recv_message() {
    ServerMessage message{ZoneStateDTO(std::vector<TileRuntimeInfo>{})};
    if (!message_queue.try_pop(message)) {
        return std::nullopt;
    }
    return message;
}

// private methods

void Connection::shutdown() {
    if (!started) {
        return;
    }
    request_queue.close();
    sender.join();
    close_protocol();
    receiver.join();
    started = false;
}

void Connection::close_protocol() {
    try {
        protocol.close();
    } catch (const std::exception&) {}
}

void Connection::require_lobby_phase() const {
    if (started) {
        throw std::logic_error("Las operaciones del lobby solo se pueden usar antes de start()");
    }
}

Connection::~Connection() { shutdown(); }
