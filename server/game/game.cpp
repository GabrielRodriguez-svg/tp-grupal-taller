#include "game.h"

#include <memory>
#include <utility>

bool Game::is_empty() const { return players.empty(); }


uint8_t Game::actual_players() {
    std::lock_guard<std::mutex> lock(mutex);
    return players.size();
}

void Game::add_player(const PlayerId& id, ClientQueue client_queue) {
    std::lock_guard<std::mutex> lock(mutex);

    players.insert({id, std::pair(client_queue, Player())});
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
