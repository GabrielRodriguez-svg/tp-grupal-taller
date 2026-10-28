#include "game.h"
#include "../../common/constants.h"

#include <chrono>
#include <cstdint>
#include <memory>
#include <mutex>
#include <thread>
#include <utility>

Game::Game(const std::string& name, const uint8_t size): receiver(std::make_shared<Queue<std::shared_ptr<Command>>>()), name(name), max_size(size) {}

Game::~Game() {}

bool Game::is_empty() const { 
    
    std::lock_guard<std::mutex> lock(mutex);
    return players.empty(); 

}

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
        try {
            queue->push(Snapshot());
        } catch (const ClosedQueue&) {
            // si se ejecuta push en la cola de un cliente cerrado que todavia no fue removido, este lanza closed queue
        }
    }    
}

const std::string& Game::get_name() const { return name; }

uint8_t Game::get_max() const { return max_size; }

uint8_t Game::get_active() const { 
    std::lock_guard<std::mutex> lock(mutex);
    return players.size(); 
}

bool Game::have_code() const { return code.has_value(); }

uint64_t Game::get_ticks() const { return total_ticks.load(); }

int Game::get_minute_of_day() const { return minute_of_day.load(); }

int Game::get_day_counting() const { return day_counting.load(); }

void Game::update_player(const PlayerID& id, const Player& player) {
    all_players.insert_or_assign(id, player);
}

bool Game::add_player(const PlayerID& id, ClientQueue client_queue) {
    std::lock_guard<std::mutex> lock(mutex);

    bool should_continue = should_keep_running();

    if (should_continue) {
        auto player = all_players.find(id);
        if (player != all_players.end()) {  // ya estuvo en el juego, le cargamos la info guardada
            players.insert({id, std::make_pair(client_queue, player->second)});
            return true;
        } else {  // es jugador nuevo
            players.insert({id, std::make_pair(client_queue, Player())});
            return true;
        }
    }
    return false;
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

    std::lock_guard<std::mutex> lock(mutex);

    process_commands();
    advance_clock();
    send_snapshots(); 
}

void Game::run() {
    // el instante en el que tiene que empezar el próximo tick
    // inicializado con el valor del instante actual
    std::chrono::steady_clock::time_point next = std::chrono::steady_clock::now();

    while (should_keep_running()) {
        bool empty = false;
        {
            std::lock_guard<std::mutex> lock(mutex);
            empty = players.empty();
            if (empty) {
                stop(); 
            }
        }

        if (empty) {
            continue;  
        }

        tick();
        next += TICK_PERIOD;
        
        std::this_thread::sleep_until(next);
    }
    receiver->close();
}
