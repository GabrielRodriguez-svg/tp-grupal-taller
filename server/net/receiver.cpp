#include "receiver.h"

#include <exception>
#include <iostream>
#include <optional>
#include <ostream>
#include <utility>

#include "common/protocol/game/game_operations.h"
#include "common/protocol/lobby/lobby_protocol.h"
#include "common/queue.h"
#include "common/socket_closed_error.h"
#include "common/thread.h"
#include "server/game/games_monitor.h"
#include "server/game/map_catalog.h"
#include "server/net/server_protocol.h"

Receiver::Receiver(ServerProtocol& protocol, MapCatalog& catalog, GamesMonitor& monitor,
                   ClientQueue client_queue, Runnable& sender_thread):
        protocol(protocol),
        catalog(catalog),
        monitor(monitor),
        game_queue(),
        client_queue(client_queue),
        sender_thread(sender_thread),
        joined(false),
        sender_started(false) {}


bool Receiver::is_joined() const { return joined; }

void Receiver::start_sender() {
    if (!sender_started) {
        sender_thread.start();
        sender_started = true;
    }
}


void Receiver::disconnect() {
    if (is_joined()) {
        try {
            game_queue->push(ClientMessage(player_name.value(), LeaveGameDTO()));
        } catch (const ClosedQueue&) {}
        leave_game();
    }
}

void Receiver::leave_game() {
    game_queue.reset();
    joined = false;
    player_name = std::nullopt;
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
                player_name = body.character_name;
                start_sender();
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
                player_name = body.character_name;
                start_sender();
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
                player_name = body.character_name;
                start_sender();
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
        case (LobbyOperation::CHECK_CODE): {
            const auto body = protocol.recv_check_code();
            if (monitor.check_code(body.code)) {
                protocol.send_lobby_status(LobbyStatus::VALID_CODE);
            } else {
                protocol.send_lobby_status(LobbyStatus::INVALID_CODE);
            }
            break;
        }
        default: {
            protocol.send_lobby_status(LobbyStatus::INVALID_OPERATION);
            break;
        }
    }
}

void Receiver::game_operation(const ClientOp::GameOperations& oper) {
    switch (oper) {
        case (ClientOp::GameOperations::MOVE): {
            auto dto = protocol.recv_move_request();
            game_queue->push(ClientMessage(player_name.value(), dto));
            break;
        }
        case (ClientOp::GameOperations::USE_ITEM): {
            auto dto = protocol.recv_use_item_request();
            game_queue->push(ClientMessage(player_name.value(), dto));
            break;
        }
        case (ClientOp::GameOperations::INTERACT_TILE): {
            auto dto = protocol.recv_interact_tile_request();
            game_queue->push(ClientMessage(player_name.value(), dto));
            break;
        }
        case (ClientOp::GameOperations::INTERACT_ENTITY): {
            auto dto = protocol.recv_interact_entity_request();
            game_queue->push(ClientMessage(player_name.value(), dto));
            break;
        }
        case (ClientOp::GameOperations::SWAP_SLOTS): {
            auto dto = protocol.recv_swap_slots_request();
            game_queue->push(ClientMessage(player_name.value(), dto));
            break;
        }
        case (ClientOp::GameOperations::CHEST_TRANSFER): {
            auto dto = protocol.recv_chest_transfer_request();
            game_queue->push(ClientMessage(player_name.value(), dto));
            break;
        }
        case (ClientOp::GameOperations::SEND_CHAT): {
            auto dto = protocol.recv_send_chat_request();
            game_queue->push(ClientMessage(player_name.value(), dto));
            break;
        }
        case (ClientOp::GameOperations::GIVE_GIFT): {
            auto dto = protocol.recv_give_gift_request();
            game_queue->push(ClientMessage(player_name.value(), dto));
            break;
        }
        case (ClientOp::GameOperations::ANSWER_GIFT): {
            auto dto = protocol.recv_answer_gift_request();
            game_queue->push(ClientMessage(player_name.value(), dto));
            break;
        }
        case (ClientOp::GameOperations::DAY_OK): {
            auto dto = protocol.recv_day_ok_response();
            game_queue->push(ClientMessage(player_name.value(), dto));
            break;
        }
        case (ClientOp::GameOperations::DONATE_ITEM): {
            auto dto = protocol.recv_donate_item_request();
            game_queue->push(ClientMessage(player_name.value(), dto));
            break;
        }
        case (ClientOp::GameOperations::DONATE_COINS): {
            auto dto = protocol.recv_donate_coins_request();
            game_queue->push(ClientMessage(player_name.value(), dto));
            break;
        }
        case (ClientOp::GameOperations::WORLD_MAP): {
            auto dto = protocol.recv_world_map_request();
            game_queue->push(ClientMessage(player_name.value(), dto));
            break;
        }
        case (ClientOp::GameOperations::REQUEST_MULTIPLAYER_CODE): {
            auto dto = protocol.recv_multiplayer_code_request();
            game_queue->push(ClientMessage(player_name.value(), dto));
            break;
        }
        case (ClientOp::GameOperations::LEAVE_GAME): {
            auto dto = protocol.recv_leave_game_request();
            game_queue->push(
                    ClientMessage(player_name.value(), dto));  // le avisamos al game que salimos
            leave_game();  // salimos del juego en el receiver y reiniciamos la queue de mensajes
                           // del juego
            break;
        }
        default: {
            // no se pushea nada si no es una operación válida ya que es la forma de respetar
            // el receiver y el sender
        }
    }
}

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
                    game_operation(is_oper.value());
                } else {  // socket cerrado
                    stop();
                    break;
                }
            }
        } catch (const SocketClosedError&) {
            stop();
            break;
        } catch (const ClosedQueue&) {
            stop();
            break;
        } catch (const std::exception& e) {
            std::cerr << e.what() << std::endl;
        }
    }
    disconnect();
    close_client_queue();
}

Receiver::~Receiver() { stop(); }
