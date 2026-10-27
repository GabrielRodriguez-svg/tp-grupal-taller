#include "receiver.h"

Receiver::Receiver(ServerProtocol& protocol, const GamesMonitor& monitor,
                   const CommandFactory& factory, ClientQueue client_queue):
        protocol(protocol), monitor(monitor), game_queue(), client_queue(client_queue) {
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

void Receiver::close_client_queue() {
    try {
        client_queue->close();
    } catch (...) {}
}

void Receiver::send_if_i_am_not_joined(const Request& rqst) {
    switch (rqst.type) {
        case (Type::create): {
            joined = true;
            // game_queue = monitor.create_and_join();
            break;
        }
        case (Type::join): {
            joined = true;
            // game_queue = monitor.join();
            break;
        }
        default: {
            // do nothing because the rqst isnt is joined/create/list when i am not joined in a game
            break;
        }
    }
}

void Receiver::send_if_i_am_joined(const Request& rqst) {
    try {
        // to do
    } catch (const ClosedQueue& cq) {
        leave_game();  // nos salimos de ese game porque ya está cerrada la queue de la partida
    }
}

void Receiver::run() {
    while (should_keep_running()) {
        try {
            auto is_rqst = protocol.recv_request();
            if (is_rqst) {
                if (!is_joined()) {  // solo aceptar 3 comandos, create, join y list
                    send_if_i_am_not_joined(is_rqst.value());
                } else {  // estoy en un game, acepto los comandos del game
                    send_if_i_am_joined(is_rqst.value());
                }
            } else {  // el socket fue cerrado, no se procesa nada mas
                stop();
                break;
            }
        } catch (const std::exception& e) {
            std::cerr << e.what() << std::endl;
        }
    }
    send_disconnect();
    close_client_queue();
}

Receiver::~Receiver() { stop(); }
