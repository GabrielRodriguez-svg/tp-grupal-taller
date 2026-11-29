#include "game.h"

#include <random>
#include <variant>

#include "common/constants.h"
#include "common/entity/entity_info.h"
#include "common/entity/entity_kind.h"
#include "common/entity/entity_removed_reason.h"
#include "common/protocol/game/client_to_server/leave_game.h"
#include "common/protocol/game/game_operations.h"
#include "common/protocol/game/server_to_client/action_result.h"
#include "common/protocol/game/server_to_client/chat_message.h"
#include "common/protocol/game/server_to_client/entity_added.h"
#include "common/protocol/game/server_to_client/entity_removed.h"
#include "common/protocol/game/server_to_client/inventory_dto.h"
#include "common/protocol/game/server_to_client/self_stats.h"
#include "common/protocol/game/server_to_client/server_msg.h"
#include "common/protocol/lobby/appearance_dto.h"
#include "common/queue.h"
#include "entity/player/vitals.h"
#include "entity/position.h"
#include "server/events/zone_event.h"
#include "server/game/action_result_game.h"
#include "server/game/entity/collision_checker.h"
#include "server/game/inventory/inventory.h"
#include "server/game/inventory/inventory_status.h"
#include "server/game/inventory/item/tool/pickaxe.h"
#include "server/game/inventory/item/tool/shovel.h"
#include "server/game/inventory/item/tool/sword.h"
#include "server/game/inventory/item/tool/watering_can.h"
#include "server/game/map/tile_position.h"

Game::Game(const std::string& name, const std::string& creator_name, const GameMap& game_map,
           RuntimeMap&& run_map, CodeGenerator& code_generator, Configuration& configuration):
        receiver(std::make_shared<Queue<ClientMessage>>()),
        game_name(name),
        creator_name(creator_name),
        code_generator(code_generator),
        configuration(configuration),
        clock(configuration.game_config.game_speed_seconds * TICKS_PER_SECOND / DAY_LENGTH_MINUTES),
        world(game_map, std::move(run_map), clock),
        collision_checker(world),
        events() {}


/*

    PRIVATE

*/


/* HELPERS */

Inventory Game::make_default_inventory() {
    auto&& inventory = Inventory();
    inventory.add_item(std::make_unique<Sword>(), ONE_UNIT);
    inventory.add_item(std::make_unique<Shovel>(), ONE_UNIT);
    inventory.add_item(std::make_unique<Pickaxe>(), ONE_UNIT);
    inventory.add_item(std::make_unique<WateringCan>(), ONE_UNIT);
    return inventory;
}

ZoneLocation Game::default_location() { return ZoneLocation{.zone = ZoneType::FARM, .subzone = 0}; }

uint32_t Game::get_random_wallet_amount() {
    std::uniform_int_distribution<uint32_t> dist(0, 100);
    return dist(gen);
}

PlayerInfo Game::get_player_info(const std::string& name, const Player& player) {
    auto appear = player.get_appearance();
    auto appear_dto = AppearanceDTO(appear.get_hair(), appear.get_hair_color(),
                                    appear.get_accessory(), appear.get_hat(), appear.get_pants(),
                                    appear.get_pants_color(), appear.get_shirt());

    return PlayerInfo(name, std::move(appear_dto));
}


void Game::process_switched_zone(const std::string& player_name, Player& player) {
    auto& location = player.get_actual_location();
    auto tile_position = player.get_tile_position();


    auto& target = world.get_trigger_target(location.zone, location.subzone, tile_position.get_x(),
                                            tile_position.get_y());

    // informamos que ese jugador se fué de esa zona a todos los demás jugadores de su misma
    // zona
    // broadcast(ServerMessage(
    //                     EntityRemovedDTO(player.get_id(), EntityRemovedReason::LEFT_ZONE)),
    //             [&player](const Player& other_player) {
    //                 return other_player.get_actual_location() == player.get_actual_location();
    //             });

    events.push_back(ZoneEvent{.type = ZoneEvent::Type::PLAYER_LEFT,
                               .player_name = player_name,
                               .player = &player,
                               .location = location});

    player.change_zone(target);

    events.push_back(ZoneEvent{.type = ZoneEvent::Type::PLAYER_JOINED,
                               .player_name = player_name,
                               .player = &player,
                               .location = location});

    // informamos a todos los jugadores de la nueva zona que se agregó una nueva entidad
    // (éste caso, un jugador)
    // auto info = AllEntityInfo(player.get_id(), player.get_kind(), player.get_subtype(),
    //                             player.get_position().get_x(), player.get_position().get_y(),
    //                             player.get_direction(), player.get_state(), player.flags(),
    //                             get_player_info(player_name, player));

    // broadcast(ServerMessage(EntityAddedDTO(std::move(info))),
    //             [&player](const Player& other_player) {
    //                 return other_player.get_actual_location() == player.get_actual_location();
    //             });
}

void Game::broadcast(const ServerMessage& message,
                     const std::function<bool(const Player&)>& filter) {
    std::vector<std::string> failed_sends{};  // para guardar los nombres de los jugadores a los que
                                              // no se les pudo avisar que se desconectó

    for (const auto& [player_name, client]: players) {
        auto& player = client.second;

        if (!player.connected()) {
            continue;  // si no está conectado, no le mandamos mensaje
        }

        if (!filter(player)) {
            continue;  // si el filtro devuelve false, no le andamos el mensaje
        }

        try {
            client.first->push(message);
        } catch (const ClosedQueue&) {
            failed_sends.push_back(player_name);  // si no se pudo avisar a un jugador, lo guardamos
                                                  // para desconectarlo
        }
    }

    for (const auto& player_name: failed_sends) {
        disconnect(player_name);
    }
}

void Game::send_to(const std::string& name, ServerMessage&& msg) {
    const auto& it = players.find(name);
    if (it != players.end()) {
        auto& player = it->second.second;
        if (!player.connected()) {
            return;
        }
        try {
            it->second.first->push(msg);
        } catch (const ClosedQueue&) {
            disconnect(name);
        }
    }
}

/* COMMANDS TO PROCESS  */

void Game::move(const std::string& name, const Direction& direction) {
    const auto& it = players.find(name);
    if (it != players.end()) {
        auto& player = it->second.second;
        player.set_direction(direction);
    }
}

void Game::use_item(const std::string& name, const uint8_t slot_idx, const uint16_t x_tile_pos,
                    const uint16_t y_tile_pos) {

    const auto& it = players.find(name);
    if (it != players.end()) {
        auto tile_pos = TilePosition(x_tile_pos, y_tile_pos);

        auto res = it->second.second.use_item(slot_idx, tile_pos, world);
        if (res != ActionResultGame::OK) {
            // appendear el evento resultante si no es ok para avisar al jugador
        } else {
            auto& player = it->second.second;
            auto& vitals = player.get_vitals();
            send_to(name, ServerMessage(SelfStatsDTO(vitals.get_life(), vitals.get_max_life(),
                                                     vitals.get_energy(), vitals.get_max_energy(),
                                                     player.get_actual_coins())));
            send_to(name, ServerMessage(InventoryDTO(player.inventory_slots())));
            send_to(name, ServerMessage(TilesChangedDTO(world.tiles_changed())));
        }
    }
}

void Game::interact_tile(const std::string& name, const uint16_t x_tile_pos,
                         const uint16_t y_tile_pos) {}

void Game::interact_entity(const std::string& name, const EntityID entity_id) {}

void Game::swap_slots(const std::string& name, const uint8_t slot_idx_1, const uint8_t slot_idx_2) {
    const auto& it = players.find(name);
    if (it != players.end()) {
        auto res = it->second.second.swap_slots(slot_idx_1, slot_idx_2);
        if (res == InventoryResponse::OK) {
            send_to(name, ServerMessage(InventoryDTO(it->second.second.inventory_slots())));
        } else {
            send_to(name, ServerMessage(ActionResultDTO(ClientOp::GameOperations::SWAP_SLOTS,
                                                        ActionResult::INVALID_SLOT)));
        }
    }
}

void Game::chest_transfer(const std::string& name, const uint16_t x_tile_pos,
                          const uint16_t y_tile_pos, const bool is_from_chest,
                          const uint8_t slot_idx, const uint8_t amount) {}

void Game::send_chat(const std::string& player_name, const std::string& text,
                     const KindMessage& kind, const std::optional<std::string>& recipient) {
    auto chat_message = ServerMessage(ChatMessageDTO(kind, player_name, text));

    if (recipient.has_value()) {
        // si hay destinatario, le mandamos el mensaje solo a él
        send_to(recipient.value(), std::move(chat_message));
    } else if (kind == KindMessage::CHEAT) {
        // si es de tipo cheat, debemos procesarlo y devolver el resultado
        // to do; procesar el cheat y devolver el resultado

    } else if (kind == KindMessage::NPC_COMMAND) {
        // procesamos lo que el npc nos pide y le devolvemos el resultado
        // to do; procesar el comando del npc y devolver el resultado

    } else if (kind == KindMessage::SYSTEM) {
        // éste caso nunca debería llegar al server, ya que system solo manda el server
        // en éste caso por más que llegue no hacemos nada.
        // do nothing
    } else {
        // si no hay destinatario, le mandamos el mensaje a todos los jugadores
        broadcast(chat_message, [](const Player&) { return true; });
    }
}

void Game::give_gift() {}

void Game::answer_gift() {}

void Game::donate_item(const std::string& name, const uint8_t slot_idx, const uint8_t amount) {}

void Game::donate_coins(const std::string& name, const uint32_t amount) {}

void Game::world_map(const std::string& name, const bool subscribe) {
    const auto& it = players.find(name);
    if (it != players.end()) {
        // en base a si está suscripto o no, el snapshot sabe a qué jugador mandarle la posición
        // de todos los jugadores en el world map, si no está suscripto, ya deja de mandarsele.
        try {
            if (subscribe) {
                it->second.second.subscribe();
            } else {
                it->second.second.unsubscribe();
            }
        } catch (const ClosedQueue&) {
            disconnect(name);
        }
    }
}

void Game::multiplayer_code(const std::string& name) {
    if (!code.has_value()) {
        code = code_generator.generate();
    }

    const auto& it = players.find(name);
    if (it != players.end()) {
        try {
            if (name != creator_name) {
                it->second.first->push(ServerMessage(
                        ActionResultDTO(ClientOp::GameOperations::REQUEST_MULTIPLAYER_CODE,
                                        ActionResult::NOT_ALLOWED_HERE)));
            } else {
                it->second.first->push(ServerMessage(ServerOp::MultiplayerCodeDTO(code.value())));
            }
        } catch (const ClosedQueue&) {
            disconnect(name);
        }
    }
}

void Game::disconnect(const std::string& name) {
    const auto& it = players.find(name);

    if (it != players.end()) {
        auto& player = it->second.second;
        auto& queue = it->second.first;

        if (!player.connected()) {
            return;
        }

        player.disconnect();
        queue.reset();

        broadcast(
                ServerMessage(EntityRemovedDTO(player.get_id(), EntityRemovedReason::DISCONNECTED)),
                [&player](const Player& other_player) {
                    return other_player.get_actual_location() == player.get_actual_location();
                });

        all_entities.erase(player.get_id());

        broadcast(ServerMessage(ChatMessageDTO(KindMessage::SYSTEM, "SERVER",
                                               name + " se ha desconectado.")),
                  [](const Player&) { return true; });

        day_cycle.untrack_player(name);

        if (clock.is_day_ended() && day_cycle.tracked_count() > 0) {
            broadcast(ServerMessage(
                              DayOkProgressDTO(static_cast<uint8_t>(day_cycle.ok_count()),
                                               static_cast<uint8_t>(day_cycle.tracked_count()))),
                      [](const Player&) { return true; });
            if (day_cycle.all_ok()) {
                start_next_day();
            }
        }
    }
}

/* SENDERS */

void Game::send_welcome(const Player& player, ClientQueue queue) {
    queue->push(ServerMessage(WelcomeDTO(player.get_id())));
}

void Game::send_zone_info(const ZoneLocation& location, ClientQueue queue) {
    auto layers = world.get_static_zone(location.zone, location.subzone);
    auto& zone_dimensions = world.get_zone_dimensions(location.zone);
    auto info_zone = ZoneInfoDTO(location.zone, location.subzone, zone_dimensions.get_width(),
                                 zone_dimensions.get_height(), std::move(layers));
    queue->push(ServerMessage(std::move(info_zone)));
}

void Game::send_zone_state(const ZoneLocation& location, ClientQueue queue) {
    auto info_run_tiles =
            world.get_runtime_zone(location.zone, location.subzone, clock.minutes_of_day());
    auto info_state = ZoneStateDTO(std::move(info_run_tiles));

    queue->push(ServerMessage(std::move(info_state)));
}

void Game::send_entities_added(const ZoneLocation& location, ClientQueue client_queue) {
    for (const auto& [_, ptr_entity]: all_entities) {

        if (ptr_entity->get_location() == location) {

            if (ptr_entity->get_kind() == EntityKind::PLAYER) {
                const auto* player = static_cast<Player*>(ptr_entity);
                auto entity_info = AllEntityInfo(
                        player->get_id(), player->get_kind(), player->get_subtype(),
                        player->get_position().get_x(), player->get_position().get_y(),
                        player->get_direction(), player->get_state(), player->flags());
                client_queue->push(ServerMessage(EntityAddedDTO(std::move(entity_info))));

            } else if (ptr_entity->get_kind() == EntityKind::DROPPED_ITEM) {
                // to do

            } else {
                auto entity_info = AllEntityInfo(
                        ptr_entity->get_id(), ptr_entity->get_kind(), ptr_entity->get_subtype(),
                        ptr_entity->get_position().get_x(), ptr_entity->get_position().get_y(),
                        ptr_entity->get_direction(), ptr_entity->get_state(), ptr_entity->flags());
                client_queue->push(ServerMessage(EntityAddedDTO(std::move(entity_info))));
            }
        }
    }
}

void Game::send_first_join(const Player& player, ClientQueue queue) {
    auto& actual_location = player.get_actual_location();
    send_welcome(player, queue);
    send_zone_info(actual_location, queue);
    send_zone_state(actual_location, queue);
    send_entities_added(actual_location, queue);
}

void Game::send_players_on_map(const Client& client) {
    std::vector<PlayerOnMap> players_on_map{};

    for (const auto& [player_name, client_pair]: players) {
        const auto& player = client_pair.second;

        if (!player.connected()) {
            continue;  // si no está conectado no lo sumamos al mapa.
        }

        // tomamos todas las posiciones de todos los jugadores para que se mande al cliente que está
        // suscripto al world map
        players_on_map.emplace_back(player.get_id(), player_name, player.get_actual_location().zone,
                                    player.get_actual_location().subzone,
                                    player.get_position().get_x(), player.get_position().get_y());
    }
    client.first->push(ServerMessage(PlayersOnMapDTO(std::move(players_on_map))));
}

void Game::send_entities(const Client& client) {
    std::vector<BaseEntityInfo> entities_info{};

    for (const auto& [_, entity_ptr]: all_entities) {
        const auto& entity = *entity_ptr;

        // como un jugador es una entidad y al desconectarse se elimina de la tabla de entidades
        // no hace falta verificar si es un player!

        entities_info.emplace_back(entity.get_id(), entity.get_position().get_x(),
                                   entity.get_position().get_y(), entity.get_direction(),
                                   entity.get_state(), entity.flags());
    }

    client.first->push(ServerMessage(SnapshotDTO(std::move(entities_info))));
}

void Game::send_self_stats(const std::string& player_name) {
    auto& client = players.at(player_name);
    const auto& vitals = client.second.get_vitals();

    client.first->push(ServerMessage(SelfStatsDTO(vitals.get_life(), vitals.get_max_life(),
                                                  vitals.get_energy(), vitals.get_max_energy(),
                                                  client.second.get_actual_coins())));
}

void Game::send_snapshots() {

    for (auto& [player_name, client]: players) {

        if (!client.second.connected()) {
            continue;  // si no está conectado, no le mandamos snapshot no verificamos
        }

        try {
            if (client.second.subscribed_to_world_map()) {
                send_players_on_map(client);
            }


        } catch (const ClosedQueue&) {
            // si se ejecuta push en la cola de un cliente cerrado que todavia no fue removido, este
            // lanza closed queue y lo mas probable es que el cliente haya salido del juego/server
            // (y no que haya salido al lobby).
            disconnect(player_name);  // lo desconectamos
        }
    }
}

/* GENERAL ACTIONS TO GAME */

void Game::update_entities() {
    for (const auto& [_, entity]: all_entities) {
        entity->update(collision_checker);
    }
}

void Game::update_players() {
    for (auto& [player_name, client]: players) {
        auto& player = client.second;

        player.update(collision_checker);
    }
}

void Game::process_commands() {
    ClientMessage msg;

    while (receiver->try_pop(msg)) {
        const auto& player_name = msg.player;

        // procesar el mensaje de éste jugador
        const auto& it = players.find(player_name);
        if (it != players.end()) {
            // auto& queue = it->second.first;
            auto& player = it->second.second;

            if (!player.connected()) {
                continue;  // si no está conectado, no procesamos el mensaje
            }

            /* Procesamod el mensaje de éste jugador */
            ClientMessageHandler handler(*this, player_name);
            std::visit(handler, msg.message);
        }
    }
}


void Game::notify_players() {
    for (auto& [player_name, client]: players) {
        auto& player = client.second;

        auto& location = player.get_actual_location();
        auto tile_position = player.get_tile_position();

        // si justo en esa posición del tile de ese jugador, hay un trigger, lo transportamos
        // y le avisamos a todos los jugadores de la zona en la que se fue y en la zona donde va
        // que la entidad se fue de uno y la entidad se unió del otro
        if (world.has_trigger(location.zone, location.subzone, tile_position.get_x(),
                              tile_position.get_y())) {
            process_switched_zone(player_name, player);
        }

        // si está suscripto
        if (player.subscribed_to_world_map()) {
            send_players_on_map(client);
        }
    }
}

void Game::advance_clock() { clock.tick(); }

/*

    PUBLIC

*/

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

            auto new_player = Player(default_location(), entity_id, Position(0, 0), Direction::NONE,
                                     EntityState::IDLE, std::move(appearance), name,
                                     get_random_wallet_amount(), std::move(default_inventory),
                                     Vitals(configuration.player_config.initial_health,
                                            configuration.player_config.initial_energy));

            new_player.connect();  // lo conectamos, ya que se acaba de unir al juego

            send_first_join(new_player, client_queue);
            players.emplace(name, std::make_pair(client_queue, std::move(new_player)));
            day_cycle.track_player(name);

            // guardamos el entity en el map
            const auto& it = players.find(name);
            all_entities.emplace(entity_id, &it->second.second);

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

void Game::tick() {

    std::lock_guard<std::mutex> lock(mutex);

    process_commands();
    update_players();
    advance_clock();
    update_unconscious_players();
    check_day_end();
    send_snapshots();
}

void Game::run() {
    // el instante en el que tiene que empezar el próximo tick
    // inicializado con el valor del instante actual
    std::chrono::steady_clock::time_point next = std::chrono::steady_clock::now();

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
    receiver->close();
}

void Game::update_unconscious_players() {
    for (auto& [player_name, client]: players) {
        if (client.second.connected() && client.second.is_unconscious()) {
            day_cycle.set_unconscious(player_name);
        }
    }
}

void Game::check_day_end() {
    if (day_ended) {
        return;
    }
    if (day_cycle.day_over(minute_of_day)) {
        day_ended = true;
        auto reason = (minute_of_day >= DAY_LENGTH_MINUTES) ? DayEndedReason::CLOCK_ENDED :
                                                              DayEndedReason::PLAYERS_UNCONSCIOUS;
        broadcast(ServerMessage(DayEndedDTO(reason)), [](const Player&) { return true; });
    }
}

void Game::start_next_day() {
    for (auto& [player_name, client]: players) {
        auto& player = client.second;
        if (!player.connected()) {
            continue;
        }
        // antes de start_new_day, que es el que borra quién durmió en cama
        player.wake_up(day_cycle.slept_in_bed(player_name));

        // to do: reposicionar en la cama si durmió ahí, o en la granja si se desmayó
    }

    world.advance_day();
    day_cycle.start_new_day();
    clock.start_new_day();

    broadcast(ServerMessage(DayStartedDTO(static_cast<uint16_t>(clock.day()))),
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
    // to do
}
