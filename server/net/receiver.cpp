#include "receiver.h"

Receiver::Receiver(ServerProtocol& protocol, MapCatalog& catalog, GamesMonitor& monitor,
                   ClientQueue client_queue, Runnable& sender_thread):
        protocol(protocol),
        catalog(catalog),
        monitor(monitor),
        // factory(factory),
        game_queue(),
        client_queue(client_queue),
        sender_thread(sender_thread) {
    joined = false;
}


bool Receiver::is_joined() const { return joined; }

void Receiver::send_disconnect() {
    if (is_joined()) {
        try {
            // game_queue.push(Disconnect(id))
        } catch (const ClosedQueue& ce) {}
        leave_game();
    }
}

void Receiver::leave_game() {
    game_queue.reset();
    joined = false;
}

void Receiver::join_game(GameQueue g_queue) {
    game_queue = g_queue;
    joined = true;
}


void Receiver::close_client_queue() {
    try {
        client_queue->close();
    } catch (...) {}
}

void Receiver::lobby_operation(const LobbyOperation& oper) {
    switch (oper) {
        case (LobbyOperation::CREATE_GAME): {
            auto body = protocol.recv_create_request();

            auto appear = Appearance(body.appearance.accessory, body.appearance.hat,
                                     body.appearance.hairstyle, body.appearance.hair_color,
                                     body.appearance.shirt, body.appearance.pants,
                                     body.appearance.pants_color);

            auto req = CreateRequirements(body.character_name, body.game_name, body.map_id,
                                          std::move(appear));

            auto res = monitor.create_and_join(client_queue, req);

            protocol.send_lobby_status(res.status);
            if (res.status == LobbyStatus::SUCCESS) {
                join_game(res.game_queue);
                protocol.send_game_id(res.game_id);
                sender_thread.start();
            }
            break;
        }
        case (LobbyOperation::JOIN_GAME): {
            auto body = protocol.recv_join_request();

            auto appear = Appearance(body.appearance.accessory, body.appearance.hat,
                                     body.appearance.hairstyle, body.appearance.hair_color,
                                     body.appearance.shirt, body.appearance.pants,
                                     body.appearance.pants_color);

            auto req = JoinRequirements(body.character_name, body.code, std::move(appear));

            auto res = monitor.join(client_queue, req);

            protocol.send_lobby_status(res.status);
            if (res.status == LobbyStatus::SUCCESS) {
                join_game(res.game_queue);
                protocol.send_game_id(res.game_id);
                sender_thread.start();
            }
            break;
        }
        case (LobbyOperation::RESUME_GAME): {
            const auto body = protocol.recv_resume_request();
            auto res = monitor.resume(client_queue,
                                      ResumeRequirements(body.character_name, body.game_id));
            protocol.send_lobby_status(res.status);
            if (res.status == LobbyStatus::SUCCESS) {
                join_game(res.game_queue);
                sender_thread.start();
            }
            break;
        }
        case (LobbyOperation::LIST_MAPS): {
            protocol.send_maps_info(catalog.get_maps_available());
            break;
        }
        case (LobbyOperation::LIST_GAMES): {
            protocol.send_games_info(monitor.list());
            break;
        }
        default: {
            protocol.send_lobby_status(LobbyStatus::INVALID_OPERATION);
            break;
        }
    }
}

// void Receiver::game_operation(const GameOperation& rqst) {
//     try {
//         // to do
//     } catch (const ClosedQueue& cq) {
//         leave_game();  // nos salimos de ese game porque ya está cerrada la queue de la partida
//     }
// }

void Receiver::run() {
    while (should_keep_running()) {
        try {
            // lobby operations
            if (!is_joined()) {
                auto is_oper = protocol.recv_lobby_operation();
                if (is_oper) {
                    lobby_operation(is_oper.value());
                } else {  // el socket fue cerrado
                    stop();
                    break;
                }
            } else {  // game operations
                auto is_oper = protocol.recv_game_operation();
                if (is_oper) {
                    // game_operation(is_oper.value());
                } else {  // socket cerrado
                    stop();
                    break;
                }
            }
        } catch (const std::exception& e) {
            std::cerr << e.what() << std::endl;
        }
    }
    send_disconnect();
    close_client_queue();
}

Receiver::~Receiver() { stop(); }
