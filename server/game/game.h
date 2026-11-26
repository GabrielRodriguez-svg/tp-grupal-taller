#ifndef __GAME_H__
#define __GAME_H__

#include <algorithm>
#include <atomic>
#include <chrono>
#include <cstdint>
#include <map>
#include <memory>
#include <mutex>
#include <optional>
#include <string>
#include <thread>
#include <utility>

#include "../../common/constants.h"
#include "../../common/protocol/game/game_operations.h"
#include "../../common/protocol/game/server_to_client/server_msg.h"
#include "../../common/queue.h"
#include "../../common/thread.h"
#include "../commands/command.h"
#include "common/protocol/game/client_to_server/client_msg.h"
#include "entity/player/appearance.h"
#include "entity/player/player.h"
#include "entity/player/zone_location.h"
#include "inventory/inventory.h"
#include "map/game_map.h"
#include "map/runtime/runtime_map.h"

#include "code_generator.h"
#include "configuration.h"
#include "day/day_cycle.h"
#include "game_result.h"
#include "world.h"

constexpr uint8_t MAX_SIZE_GAME = 4;
constexpr uint8_t MAX_ZONES = 4;

using ClientQueue = std::shared_ptr<Queue<ServerMessage>>;

using Client = std::pair<ClientQueue, Player>;

using Players = std::map<std::string, Client>;

// shared ya que muchos clientes pueden apuntar a la misma queue
using GameQueue = std::shared_ptr<Queue<ClientMessage>>;

// game loop
class Game: public Thread {
private:
    mutable std::mutex mutex;

    GameQueue receiver;
    CodeGenerator& code_generator;
    Configuration& configuration;
    World world;
    DayCycle day_cycle;


    std::atomic<uint64_t> total_ticks{0};
    std::atomic<int> minute_of_day{0};
    std::atomic<int> day_counting{1};
    bool day_ended = false;

    Players players;
    const std::string name;

    std::optional<std::string> code;

    Inventory make_default_inventory();

    void process_commands();

    void advance_clock();

    void send_snapshots();

    void send_zone_info(const ZoneLocation& location, ClientQueue client_queue);

    void send_zone_state(const ZoneLocation& location, ClientQueue client_queue);

    void send_first_join(const Player& player, ClientQueue client_queue);

    void update_unconscious_players();

    void check_day_end();

    template <typename DTO>
    void broadcast(const DTO& dto);

    void start_next_day();

public:
    Game(const std::string& name, const GameMap& game_map, RuntimeMap&& run_map,
         CodeGenerator& code_generator, Configuration& configuration);

    const std::string& get_name() const;

    uint8_t get_max() const;

    uint64_t get_ticks() const;

    std::string get_code() const;

    int get_minute_of_day() const;

    int get_day_counting() const;

    bool has_code() const;

    AddPlayerResult add_player(const std::string& player_name, ClientQueue client_queue,
                               Appearance&& appear);

    ReconnectPlayerResult reconnect_player(const std::string& player_name,
                                           ClientQueue client_queue);

    void disconnect_player(const std::string& name);

    uint8_t get_joined_players() const;

    // retorna un booleano que indica si no hay más jugadores conectados
    // toma mutex de jugadores, ya que pueden estarse conectando/desconectando
    bool no_players_connected();

    GameQueue get_game_queue() const;

    void tick();

    void run() override;

    // los comandos lo usan cuando un jugador da el ok para el fin del día
    void player_ok(const std::string& player_name);

    ~Game() override;
};


#endif  // __GAME_H__
