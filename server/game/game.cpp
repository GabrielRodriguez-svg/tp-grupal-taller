#include "game.h"

#include <random>
#include <variant>

#include "common/protocol/game/client_to_server/leave_game.h"
#include "common/protocol/game/game_operations.h"
#include "common/protocol/game/server_to_client/chat_message.h"
#include "entity/player/vitals.h"
#include "entity/position.h"

Game::Game(const std::string& name, const std::string& creator_name, const GameMap& game_map,
           RuntimeMap&& run_map, CodeGenerator& code_generator, Configuration& configuration):
        receiver(std::make_shared<Queue<ClientMessage>>()),
        name(name),
        creator_name(creator_name),
        code_generator(code_generator),
        configuration(configuration),
        world(game_map, std::move(run_map)) {}


/*

    PRIVATE

*/


/* HELPERS */

Inventory Game::make_default_inventory() {
    auto&& inventory = Inventory();
    // to do --> agregar las 4 herramientas
    return inventory;
}

ZoneLocation Game::default_location() { return ZoneLocation{.zone = ZoneType::FARM, .subzone = 0}; }

uint32_t Game::get_random_wallet_amount() {
    std::uniform_int_distribution<uint32_t> dist(0, 100);
    return dist(gen);
}

void Game::broadcast(const ServerMessage& message,
                     const std::function<bool(const Player&)>& filter) {
    std::vector<std::string> failed_sends{};  // para guardar los nombres de los jugadores a los que
                                              // no se les pudo avisar que se desconectó

    for (const auto& [player_name, client]: players) {
        auto& player = client.second;

        if (!player.connected()) {
            continue;  // si no está conectado, no le mandamos snapshot no verificamos
        }

        if (!filter(player)) {
            continue;  // si el filtro devuelve false, no le mandamos snapshot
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

/* COMMANDS TO PROCESS  */

void Game::move(const std::string& name, const Direction& direction) {}

void Game::use_item(const std::string& name, const uint8_t slot_idx, const uint16_t x_tile_pos,
                    const uint16_t y_tile_pos) {}

void Game::interact_tile(const std::string& name, const uint16_t x_tile_pos,
                         const uint16_t y_tile_pos) {}

void Game::interact_entity(const std::string& name, const EntityID entity_id) {}

void Game::swap_slots(const std::string& name, const uint8_t slot_idx_1, const uint8_t slot_idx_2) {
}

void Game::chest_transfer(const std::string& name, const uint16_t x_tile_pos,
                          const uint16_t y_tile_pos, const bool is_from_chest,
                          const uint8_t slot_idx, const uint8_t amount) {}

void Game::send_chat(const std::string& player_name, const std::string& text,
                     const KindMessage& kind, const std::optional<std::string>& recipient) {
    auto chat_message = ServerMessage(ChatMessageDTO(kind, player_name, text));

    if (recipient.has_value()) {
        // si hay destinatario, le mandamos el mensaje solo a él
        const auto& it = players.find(recipient.value());
        if (it != players.end()) {
            try {
                it->second.first->push(chat_message);
            } catch (const ClosedQueue&) {
                disconnect(recipient.value());
            }
        }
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

void Game::day_ok(const std::string& name) {}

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
    }
}

/* SENDERS */

void Game::send_snapshots() {

    for (auto& [player_name, client]: players) {

        if (!client.second.connected()) {
            continue;  // si no está conectado, no le mandamos snapshot no verificamos
        }

        try {
            // to -> do; enviar snapshot a cada cliente y además si el cliente ésta suscripto
            // mandar el world_map; si no lo está entonces no se le manda.
            // auto& queue = client.first;
            // auto& player = client.second;


            // to do; send snapshot
        } catch (const ClosedQueue&) {
            // si se ejecuta push en la cola de un cliente cerrado que todavia no fue removido, este
            // lanza closed queue y lo mas probable es que el cliente haya salido del juego/server
            // (y no que haya salido al lobby).
            disconnect(player_name);  // lo desconectamos
        }
    }
}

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
    auto info_run_tiles = world.get_runtime_zone(location.zone, location.subzone, minute_of_day);
    auto info_state = ZoneStateDTO(std::move(info_run_tiles));

    queue->push(ServerMessage(std::move(info_state)));
}

void Game::send_first_join(const Player& player, ClientQueue queue) {
    auto& actual_location = player.get_actual_location();
    send_welcome(player, queue);
    send_zone_info(actual_location, queue);
    send_zone_state(actual_location, queue);
}

/* GENERAL ACTIONS TO GAME */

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

void Game::advance_clock() {

    uint64_t ticks = ++total_ticks;  // ++ suma 1 al valor guardado y lo asigna a la variable ticks

    if (ticks % TICKS_PER_GAME_MINUTE == 0) {

        // el reloj se queda en el ultimo minuto, todavía no reinicia ni actualiza el día
        if (minute_of_day < DAY_LENGTH_MINUTES) {
            minute_of_day += 1;
        }
    }
}

/*

    PUBLIC

*/

const std::string& Game::get_name() const { return name; }

uint8_t Game::get_max() const { return configuration.game_config.size_per_game; }

uint64_t Game::get_ticks() const { return total_ticks.load(); }

std::string Game::get_code() const { return code.value(); }

int Game::get_minute_of_day() const { return minute_of_day.load(); }

int Game::get_day_counting() const { return day_counting.load(); }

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
    advance_clock();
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

Game::~Game() {
    // to do
}
