#include <algorithm>
#include <chrono>
#include <cstdint>
#include <functional>
#include <memory>
#include <mutex>
#include <optional>
#include <stdexcept>
#include <string>
#include <system_error>
#include <thread>
#include <utility>

#include "common/constants.h"
#include "common/entity/entity_state.h"
#include "common/protocol/game/client_to_server/kind.h"
#include "common/protocol/game/direction.h"
#include "common/protocol/game/server_to_client/chat_message.h"
#include "common/protocol/game/server_to_client/clock.h"
#include "common/protocol/game/server_to_client/day_ended.h"
#include "common/protocol/game/server_to_client/day_started.h"
#include "common/protocol/game/server_to_client/entity_added.h"
#include "common/protocol/game/server_to_client/server_msg.h"
#include "entity/player/vitals.h"
#include "entity/position.h"
#include "server/game/client_message_handler.h"
#include "server/game/configuration.h"
#include "server/game/entity/collision_checker.h"
#include "server/game/entity/player/appearance.h"
#include "server/game/entity/player/player.h"
#include "server/game/game_result.h"

#include "game.h"
#include "games_monitor.h"

const std::string& Game::get_name() const { return game_name; }

uint8_t Game::get_max() const { return configuration.game_config.size_per_game; }

std::string Game::get_code() const { return code.value(); }

int Game::get_minute_of_day() const { return clock.minutes_of_day(); }

int Game::get_day_counting() const { return clock.day(); }

bool Game::has_code() const { return code.has_value(); }


AddPlayerResult Game::add_player(const std::string& name, ClientQueue client_queue,
                                 Appearance&& appearance) {
    std::lock_guard<std::mutex> lock(mutex);

    if (should_keep_running()) {

        // verificamos que no esté lleno
        if (players.size() >= configuration.game_config.size_per_game) {
            return AddPlayerResult::GAME_FULL;
        }

        const auto& player = players.find(name);
        if (player != players.end()) {  // ya hay uno con su nombre / no es válido
            return AddPlayerResult::NAME_TAKEN;
        } else {  // es jugador nuevo y es válido

            auto default_inventory = make_default_inventory();
            auto entity_id = id_generator.next();
            auto spawn_position = random_player_spawn_position();

            auto new_player = Player(default_location(), entity_id, std::move(spawn_position),
                                     Direction::NONE, EntityState::IDLE, std::move(appearance),
                                     name, get_random_wallet_amount(), std::move(default_inventory),
                                     Vitals(configuration.player_config.initial_health,
                                            configuration.player_config.initial_energy));

            new_player.connect();  // lo conectamos, ya que se acaba de unir al juego

            auto [player_it, inserted] =
                    players.emplace(name, std::make_pair(client_queue, std::move(new_player)));
            if (!inserted) {
                return AddPlayerResult::NAME_TAKEN;
            }
            day_cycle.track_player(name);

            // guardamos el entity en el map
            auto& inserted_player = player_it->second.second;
            all_entities.emplace(entity_id, &inserted_player);
            send_first_join(inserted_player, client_queue);
            broadcast_player_added(inserted_player);

            // avisamos a todos los jugadores que se unió uno nuevo
            broadcast(ServerMessage(ChatMessageDTO(KindMessage::SYSTEM, "SERVER",
                                                   name + " se ha unido al juego.")),
                      [](const Player&) { return true; });

            return AddPlayerResult::OK;
        }
    }
    return AddPlayerResult::ERROR;
}

ReconnectPlayerResult Game::reconnect_player(const std::string& name, ClientQueue client_queue) {
    std::lock_guard<std::mutex> lock(mutex);

    if (should_keep_running()) {

        const auto& pair = players.find(name);
        if (pair == players.end()) {  // no existe el jugador
            return ReconnectPlayerResult::PLAYER_NOT_FOUND;
        } else if (pair->second.second.connected()) {
            return ReconnectPlayerResult::ALREADY_CONNECTED;
        } else {
            auto& player = pair->second.second;
            auto& queue = pair->second.first;

            // lo reconectamos
            player.connect();
            day_cycle.track_player(name);
            if (player.is_unconscious()) {
                day_cycle.set_unconscious(name);
            }
            queue = client_queue;

            // conectamos la entidad
            all_entities.emplace(player.get_id(), &player);

            // se manda al entrar al juego, antes de las snapshots
            send_first_join(player, queue);
            broadcast_player_added(player);

            // avisamos a todos los jugadores que se unió uno nuevo
            broadcast(ServerMessage(ChatMessageDTO(KindMessage::SYSTEM, "SERVER",
                                                   name + " se ha unido al juego.")),
                      [](const Player&) { return true; });
            return ReconnectPlayerResult::OK;
        }
    }
    return ReconnectPlayerResult::ERROR;
}

uint8_t Game::get_joined_players() const {
    std::lock_guard<std::mutex> lock(mutex);
    return players.size();
}

bool Game::no_players_connected() {
    std::lock_guard<std::mutex> lock(mutex);
    return std::none_of(players.begin(), players.end(),
                        [](const auto& pair) { return pair.second.second.connected(); });
}

GameQueue Game::get_game_queue() const { return receiver; }

bool Game::has_failed() const { return failed.load(); }

void Game::tick() {

    std::lock_guard<std::mutex> lock(mutex);

    process_commands();
    update_players();
    update_entities();
    notify_players();
    advance_clock();
    update_unconscious_players();
    check_day_end();
    send_snapshots();
}

void Game::run() {
    // el instante en el que tiene que empezar el próximo tick
    // inicializado con el valor del instante actual
    std::chrono::steady_clock::time_point next = std::chrono::steady_clock::now();

    const auto close_receiver = [this] {
        try {
            receiver->close();
        } catch (const std::runtime_error&) {}
    };

    try {
        while (should_keep_running()) {
            if (no_players_connected()) {
                // sin jugadores conectados el juego no avanza, pero tampoco se cierra: así
                // un jugador que se desconectó puede reanudar la partida más tarde
                std::this_thread::sleep_for(TICK_PERIOD);
                next = std::chrono::steady_clock::now();
                continue;
            }

            tick();
            next += TICK_PERIOD;

            std::this_thread::sleep_until(next);
        }
    } catch (...) {
        close_receiver();
        failed.store(true);
        throw;
    }

    close_receiver();
}

void Game::update_unconscious_players() {
    for (auto& [player_name, client]: players) {
        if (client.second.connected() && client.second.is_unconscious()) {
            day_cycle.set_unconscious(player_name);
        }
    }
}

void Game::check_day_end() {
    if (day_end_notified) {
        return;
    }
    const auto clock_ended = clock.is_day_ended();
    if (!clock_ended && !day_cycle.all_unconscious()) {
        return;
    }

    day_end_notified = true;
    clock.end_day();
    const auto reason =
            clock_ended ? DayEndedReason::CLOCK_ENDED : DayEndedReason::PLAYERS_UNCONSCIOUS;
    broadcast(ServerMessage(DayEndedDTO(reason)), [](const Player&) { return true; });
}

void Game::start_next_day() {
    for (auto& [player_name, client]: players) {
        auto& player = client.second;
        if (!player.connected()) {
            continue;
        }
        // antes de start_new_day, que es el que borra quién durmió en cama
        player.wake_up(day_cycle.slept_in_bed(player_name));
        send_self_stats(player_name);

        // to do: reposicionar en la cama si durmió ahí, o en la granja si se desmayó
    }

    world.advance_day();
    day_cycle.start_new_day();
    clock.start_new_day();
    day_end_notified = false;

    broadcast(ServerMessage(DayStartedDTO(static_cast<uint16_t>(clock.day()))),
              [](const Player&) { return true; });
    broadcast(ServerMessage(ClockDTO(static_cast<uint16_t>(clock.day()),
                                     static_cast<uint16_t>(clock.minutes_of_day()))),
              [](const Player&) { return true; });
}

void Game::day_ok(const std::string& name) {
    if (!clock.is_day_ended()) {
        return;
    }

    const auto& pair = players.find(name);
    if (pair == players.end() || !pair->second.second.connected()) {
        return;
    }

    day_cycle.give_ok(name);
    broadcast(ServerMessage(DayOkProgressDTO(static_cast<uint8_t>(day_cycle.ok_count()),
                                             static_cast<uint8_t>(day_cycle.tracked_count()))),
              [](const Player&) { return true; });

    if (day_cycle.all_ok()) {
        start_next_day();
    }
}

Game::~Game() {
    stop();
    try {
        receiver->close();
    } catch (const std::runtime_error&) {}
    try {
        join();
    } catch (const std::system_error&) {}
}
