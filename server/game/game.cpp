#include "game.h"

#include <random>

#include "entity/player/vitals.h"
#include "entity/position.h"

Game::Game(const std::string& name, const GameMap& game_map, RuntimeMap&& run_map,
           CodeGenerator& code_generator, Configuration& configuration):
        receiver(std::make_shared<Queue<ClientMessage>>()),
        name(name),
        code_generator(code_generator),
        configuration(configuration),
        world(game_map, std::move(run_map)) {}


/*

    Private

*/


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

void Game::advance_clock() {

    uint64_t ticks = ++total_ticks;  // ++ suma 1 al valor guardado y lo asigna a la variable ticks

    if (ticks % TICKS_PER_GAME_MINUTE == 0) {

        // el reloj se queda en el ultimo minuto, todavía no reinicia ni actualiza el día
        if (minute_of_day < DAY_LENGTH_MINUTES) {
            minute_of_day += 1;
        }
    }
}


void Game::disconnect_player(const std::string& name) {
    std::lock_guard<std::mutex> lock(mutex);

    const auto& it = players.find(name);

    if (it != players.end()) {
        auto& player = it->second.second;
        auto& queue = it->second.first;

        if (!player.connected()) {
            return;
        }

        player.disconnect();
        queue.reset();

        // tiene que estár conectado, lo desconectamos
        auto it_ent = all_entities.find(player.get_id());
        all_entities.erase(it_ent);
    }
}

void Game::process_commands() {

    ClientMessage msg;

    while (receiver->try_pop(msg)) {
        const auto& player_name = msg.player;

        // procesar el mensaje de éste jugador
        const auto& it = players.find(player_name);
        if (it != players.end()) {
            auto& queue = it->second.first;
            auto& player = it->second.second;

            if (!player.connected()) {
                continue;  // si no está conectado, no procesamos el mensaje
            }
        }
    }
}

void Game::send_snapshots() {

    for (const auto& [player_name, client]: players) {
        try {
            // to -> do; enviar snapshot a cada cliente
            // auto& queue = client.first;
            // auto& player = client.second;

            // to do; send snapshot
        } catch (const ClosedQueue&) {
            // si se ejecuta push en la cola de un cliente cerrado que todavia no fue removido, este
            // lanza closed queue y lo mas probable es que el cliente haya salido del juego/server
            // (y no que haya salido al lobby).
            disconnect_player(player_name);  // lo desconectamos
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


/*

    Public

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
            send_first_join(new_player, client_queue);
            players.emplace(name, std::make_pair(client_queue, std::move(new_player)));

            // guardamos el entity en el mapa
            const auto& it = players.find(name);
            all_entities.emplace(entity_id, &it->second.second);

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
    return std::any_of(players.begin(), players.end(),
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
        bool empty = false;
        {
            empty = no_players_connected();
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

Game::~Game() {
    // to do
}
