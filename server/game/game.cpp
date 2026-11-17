#include "game.h"

#include <chrono>
#include <cstdint>
#include <memory>
#include <mutex>
#include <thread>
#include <utility>

#include "../../common/constants.h"

#include "appearance.h"
#include "game_result.h"

Game::Game(const std::string& name, const uint8_t size, const GameMap& game_map):
        receiver(std::make_shared<Queue<std::shared_ptr<Command>>>()),
        name(name),
        max_size(size),
        game_map(game_map) {}

Game::~Game() {}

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
        if (cmnd) {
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
            // si se ejecuta push en la cola de un cliente cerrado que todavia no fue removido, este
            // lanza closed queue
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

void Game::update_player(const std::string& name, const Player& player) {
    all_players.insert_or_assign(name, player);
}

AddPlayerResult Game::add_player(const std::string& name, ClientQueue client_queue,
                                 Appearance&& appearance) {
    std::lock_guard<std::mutex> lock(mutex);

    if (should_keep_running()) {

        // verificamos que no esté lleno
        if (all_players.size() >= max_size) {
            return AddPlayerResult::GAME_FULL;
        }

        const auto& player = all_players.find(name);
        if (player != all_players.end()) {  // ya hay uno con su nombre / no es válido
            return AddPlayerResult::NAME_TAKEN;
        } else {  // es jugador nuevo y es válido

            players.insert({name, std::make_pair(client_queue,
                                                 Player(0, 0, std::move(appearance), name))});
            all_players.insert({name, Player(0, 0, std::move(appearance), name)});

            return AddPlayerResult::OK;
        }
    }
    return AddPlayerResult::ERROR;
}

bool Game::is_multiplayer() const { return code.has_value(); }

std::optional<std::string> Game::get_code() const { return code; }

ReconnectPlayerResult Game::reconnect_player(const std::string& name, ClientQueue client_queue) {
    std::lock_guard<std::mutex> lock(mutex);

    if (should_keep_running()) {

        // ya está conectado;
        auto cant = players.count(name);
        if (cant != 0) {
            return ReconnectPlayerResult::ALREADY_CONNECTED;
        }

        const auto& player = all_players.find(name);
        if (player == all_players.end()) {  // no existe el jugador
            return ReconnectPlayerResult::PLAYER_NOT_FOUND;
        } else {
            players.insert_or_assign(name, std::make_pair(client_queue, player->second));
            return ReconnectPlayerResult::OK;
        }
    }
    return ReconnectPlayerResult::ERROR;
}

uint8_t Game::disconnect_player(const std::string& name) {
    std::lock_guard<std::mutex> lock(mutex);

    auto player = players.find(name);

    if (player != players.end()) {
        player->second.first.reset();  // se borra el puntero de la cola

        update_player(name, player->second.second);
        players.erase(name);
    }

    return players.size();
}

GameQueue Game::get_game_queue() const { return receiver; }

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
