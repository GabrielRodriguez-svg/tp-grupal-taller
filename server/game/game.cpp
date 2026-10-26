#include "game.h"
#include "../../common/constants.h"

#include <cstdint>
#include <memory>
#include <mutex>
#include <utility>

Game::Game(const std::string& name, const uint8_t size): receiver(std::make_shared<Queue<std::shared_ptr<Command>>>()), name(name), max_size(size) {}

Game::~Game() {}

bool Game::is_empty() const { return players.empty(); }





void Game::advance_clock() {
    
    uint64_t ticks = ++total_ticks;  // ++ suma 1 al valor guardado y lo asigna a la variable ticks

    if (ticks % TICKS_PER_GAME_MINUTE == 0) {
        
        // el reloj se queda en el ultimo minuto, todavía no reinicia ni actualiza el día
        if (minute_of_day < DAY_LENGTH_MINUTES) {
            minute_of_day += 1;
        }
    }
}

void Game::process_commands() {

    std::shared_ptr<Command> cmnd;
    
    while (receiver->try_pop(cmnd)) {
        if (cmnd){
            cmnd->execute();
        }
    }
}

void Game::send_snapshots() {
    for (auto& pair: players) {
        auto& queue = pair.second.first;
        queue->push(Snapshot());
    }
}

const std::string& Game::get_name() const { return name; }

uint8_t Game::get_max() const { return max_size; }

uint8_t Game::get_active() const { return players.size(); }

bool Game::have_code() const { return code.has_value(); }

uint64_t Game::get_ticks() const { return total_ticks.load(); }

int Game::get_minute_of_day() const { return minute_of_day.load(); }

int Game::get_day_counting() const { return day_counting.load(); }

void Game::update_player(const PlayerID& id, const Player& player) {
    all_players.insert_or_assign(id, player);
}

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

void Game::tick() {
    process_commands();
    advance_clock();
    send_snapshots();
}

void Game::run() {
    while (should_keep_running()) {
        if (is_empty()) {
            stop();
        } else {

            tick();

            // este bloque se pasa a process_commands

            // procesar los command de cada jugador
            // auto cmnd = std::shared_ptr<Command>();
            // auto are_command = receiver->try_pop(cmnd);
            // if (are_command) {
            //     cmnd->execute();
            // }


            //este bloque se pasa a send_snapshots

            // mandar los estados y la snapshot
            // for (auto& pair: players) {
            //     auto& queue = pair.second.first;
            //     queue->push(Snapshot());
            // }

            // planificar el delay
        }
    }
}
