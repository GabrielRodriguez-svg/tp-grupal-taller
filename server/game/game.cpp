#include "game.h"

#include <cstdint>
#include <memory>
#include <mutex>
#include <utility>

bool Game::is_empty() const { return players.empty(); }


const std::string& Game::get_name() const { return name; }

uint8_t Game::get_max() const { return max_size; }

uint8_t Game::get_active() const { return players.size(); }

bool Game::have_code() const { return code.has_value(); }

void Game::add_player(const PlayerID& id, ClientQueue client_queue) {
    std::lock_guard<std::mutex> lock(mutex);

    auto player = all_players.find(id);
    if (player != all_players.end()) {  // ya estuvo en el juego, le cargamos la info guardada
        players.insert({id, std::make_pair(client_queue, player->second)});
    } else {  // es jugador nuevo
        players.insert({id, std::make_pair(client_queue, Player())});
    }
}

uint8_t Game::remove_player(const PlayerID& id) {
    std::lock_guard<std::mutex> lock(mutex);

    auto player = players.find(id);
    if (player != players.end()) {
        player->second.first.reset();  // se borra el puntero de la cola
        update_player(id, player->second.second);
        players.erase(id);
    }

    return players.size();
}

GameQueue Game::get_game_queue() const {
    return receiver;  // por copia el ptr
}

void Game::run() {
    while (should_keep_running()) {
        if (is_empty()) {
            stop();
        } else {

            // procesar los command de cada jugador
            auto cmnd = std::make_unique<Command>();
            auto are_command = receiver->try_pop(cmnd);
            if (are_command) {
                cmnd->execute();
            }

            // mandar los estados y la snapshot
            for (auto& pair: players) {
                auto& queue = pair.second.first;
                queue->push(Snapshot());
            }

            // planificar el delay
        }
    }
}
