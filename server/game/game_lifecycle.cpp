#include <algorithm>
#include <chrono>
#include <cstdint>
#include <exception>
#include <functional>
#include <iostream>
#include <memory>
#include <mutex>
#include <optional>
#include <stdexcept>
#include <string>
#include <system_error>
#include <thread>
#include <utility>

#include "common/constants.h"
#include "common/entity/entity_removed_reason.h"
#include "common/entity/entity_state.h"
#include "common/loader/trigger_target.h"
#include "common/protocol/game/client_to_server/kind.h"
#include "common/protocol/game/direction.h"
#include "common/protocol/game/server_to_client/chat_message.h"
#include "common/protocol/game/server_to_client/clock.h"
#include "common/protocol/game/server_to_client/day_ended.h"
#include "common/protocol/game/server_to_client/day_started.h"
#include "common/protocol/game/server_to_client/entity_added.h"
#include "common/protocol/game/server_to_client/entity_removed.h"
#include "common/protocol/game/server_to_client/server_msg.h"
#include "common/protocol/inventory/item_type.h"
#include "common/protocol/lobby/color.h"
#include "entity/player/vitals.h"
#include "entity/position.h"
#include "server/game/client_message_handler.h"
#include "server/game/configuration.h"
#include "server/game/entity/collision_checker.h"
#include "server/game/entity/player/appearance.h"
#include "server/game/entity/player/player.h"
#include "server/game/game_result.h"
#include "server/game/inventory/item/item_factory.h"
#include "server/game/map/zone_location.h"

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

    if (clock_ended) {
        for (auto& [player_name, client]: players) {
            auto& player = client.second;
            if (!player.connected()) {
                continue;
            }
            const auto in_bed =
                    world.is_bed_tile(player.get_actual_location(), player.get_tile_position());
            day_cycle.set_in_bed(player_name, in_bed);
            if (in_bed) {
                player.start_sleeping();
            }
        }
    }

    day_end_notified = true;
    clock.end_day();
    const auto reason =
            clock_ended ? DayEndedReason::CLOCK_ENDED : DayEndedReason::PLAYERS_UNCONSCIOUS;
    broadcast(ServerMessage(DayEndedDTO(reason)), [](const Player&) { return true; });
}

void Game::start_next_day() {
    const auto beds = world.get_bed_tiles();
    size_t bed_index = 0;
    for (auto& [player_name, client]: players) {
        auto& player = client.second;
        if (!player.connected()) {
            continue;
        }
        const auto previous_location = player.get_actual_location();
        // antes de start_new_day, que es el que borra quién durmió en cama
        player.wake_up(day_cycle.slept_in_bed(player_name));
        if (!beds.empty()) {
            const auto& bed = beds[bed_index % beds.size()];
            const TriggerTarget bed_location(ZoneType::HOUSE, 0,
                                             TilePosition(bed.get_x(), bed.get_y()));
            const ZoneLocation house_location{.zone = ZoneType::HOUSE, .subzone = 0};
            const bool changing_zone = previous_location != house_location;
            if (changing_zone) {
                broadcast(ServerMessage(EntityRemovedDTO(player.get_id(),
                                                         EntityRemovedReason::LEFT_ZONE)),
                          [&previous_location](const Player& other_player) {
                              return other_player.get_actual_location() == previous_location;
                          });
            }
            player.change_zone(bed_location);

            if (changing_zone) {
                const auto& queue = players.at(player_name).first;
                send_zone_info(house_location, queue);
                send_zone_state(house_location, queue);
                send_entities_added(house_location, queue);
                broadcast_player_added(player);

                if (previous_location.zone == ZoneType::DUNGEON &&
                    std::none_of(players.begin(), players.end(),
                                 [&player_name, &previous_location](const auto& entry) {
                                     return entry.first != player_name &&
                                            entry.second.second.connected() &&
                                            entry.second.second.get_actual_location() ==
                                                    previous_location;
                                 })) {
                    remove_dungeon_entities_from_snapshot(previous_location);
                    world.reset_dungeon_room(previous_location.subzone);
                }
            }
            if (previous_location.zone == ZoneType::DUNGEON) {
                active_skull_encounters.erase(player.get_id());
                damaged_during_skull_encounter.erase(player.get_id());
            }
            ++bed_index;
        }
        send_self_stats(player_name);
    }

    world.advance_day();
    market.start_new_day();
    day_cycle.start_new_day();
    clock.start_new_day();
    day_end_notified = false;

    broadcast(ServerMessage(DayStartedDTO(static_cast<uint16_t>(clock.day()))),
              [](const Player&) { return true; });
    broadcast(ServerMessage(ClockDTO(static_cast<uint16_t>(clock.day()),
                                     static_cast<uint16_t>(clock.minutes_of_day()))),
              [](const Player&) { return true; });

    save_progress();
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

void Game::set_save_callback(std::function<void(const SavedGame&)> callback) {
    save_callback = std::move(callback);
}

SavedGame Game::make_saved_game() const {
    SavedGame saved;
    saved.name = game_name;
    saved.creator = creator_name;
    saved.map_id = map_id;
    saved.day = static_cast<uint16_t>(clock.day());
    saved.code = code.value_or("");
    saved.center = community_center.export_progress();
    saved.money_set_reward_active = market.has_money_set_reward();

    for (const auto& [player_name, client]: players) {
        const Player& player = client.second;
        const auto& appearance = player.get_appearance();
        const auto& vitals = player.get_vitals();
        const auto location = player.get_location();

        SavedPlayer saved_player;
        saved_player.name = player_name;
        saved_player.accessory = static_cast<uint8_t>(appearance.get_accessory());
        saved_player.hat = static_cast<uint8_t>(appearance.get_hat());
        saved_player.hair = static_cast<uint8_t>(appearance.get_hair());
        saved_player.hair_r = appearance.get_hair_color().red;
        saved_player.hair_g = appearance.get_hair_color().green;
        saved_player.hair_b = appearance.get_hair_color().blue;
        saved_player.shirt = static_cast<uint8_t>(appearance.get_shirt());
        saved_player.pants = static_cast<uint8_t>(appearance.get_pants());
        saved_player.pants_r = appearance.get_pants_color().red;
        saved_player.pants_g = appearance.get_pants_color().green;
        saved_player.pants_b = appearance.get_pants_color().blue;
        saved_player.coins = player.get_wallet().get_amount();
        saved_player.life = vitals.get_life();
        saved_player.max_life = vitals.get_max_life();
        saved_player.energy = vitals.get_energy();
        saved_player.max_energy = vitals.get_max_energy();
        saved_player.zone = static_cast<uint8_t>(location.zone);
        saved_player.subzone = static_cast<uint8_t>(location.subzone);
        saved_player.x = player.get_position().get_x();
        saved_player.y = player.get_position().get_y();

        const auto slots = player.get_inventory().list_items();
        for (size_t index = 0; index < slots.size(); ++index) {
            const auto& slot = slots[index];
            if (slot.info.item_type == static_cast<uint8_t>(ItemType::NONE)) {
                continue;
            }
            saved_player.slots.push_back(SavedSlot{static_cast<uint8_t>(index), slot.info.item_type,
                                                   slot.info.subtype, slot.info.quality,
                                                   slot.amount});
        }
        saved.players.push_back(std::move(saved_player));
    }
    return saved;
}

void Game::save_progress() {
    if (!save_callback) {
        return;
    }
    try {
        save_callback(make_saved_game());
    } catch (const std::exception& error) {

        std::cerr << "no se pudo guardar la partida '" << game_name << "': " << error.what()
                  << std::endl;
    }
}

void Game::restore(const SavedGame& saved) {
    std::lock_guard<std::mutex> lock(mutex);

    clock.restore_day(saved.day);
    if (!saved.code.empty()) {
        code = saved.code;
    }
    market.restore_money_set_reward(saved.money_set_reward_active);
    community_center.restore_progress(saved.center);

    for (const SavedPlayer& data: saved.players) {
        Inventory inventory;
        for (const SavedSlot& slot: data.slots) {
            auto item = make_item(ItemInfo{
                    .item_type = slot.item_type, .subtype = slot.subtype, .quality = slot.quality});
            if (item) {
                inventory.add_item_at_index(std::move(item), slot.index, slot.amount);
            }
        }

        // el máximo se fija al construir; después se pone la vida y energía que tenía
        Vitals vitals(data.max_life, data.max_energy);
        vitals.set_life(data.life);
        vitals.set_energy(data.energy);

        Appearance appearance(static_cast<AccessoryID>(data.accessory),
                              static_cast<HatID>(data.hat), static_cast<HairID>(data.hair),
                              Color{data.hair_r, data.hair_g, data.hair_b},
                              static_cast<ShirtID>(data.shirt), static_cast<PantsID>(data.pants),
                              Color{data.pants_r, data.pants_g, data.pants_b});

        Player player(
                ZoneLocation{.zone = static_cast<ZoneType>(data.zone), .subzone = data.subzone},
                id_generator.next(), Position(data.x, data.y), Direction::NONE, EntityState::IDLE,
                std::move(appearance), data.name, data.coins, std::move(inventory),
                std::move(vitals));


        players.emplace(data.name, std::make_pair(std::make_shared<Queue<ServerMessage>>(),
                                                  std::move(player)));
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
