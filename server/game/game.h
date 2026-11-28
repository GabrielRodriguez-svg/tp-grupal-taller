#ifndef __GAME_H__
#define __GAME_H__

#include <algorithm>
#include <atomic>
#include <chrono>
#include <cstdint>
#include <functional>
#include <map>
#include <memory>
#include <mutex>
#include <optional>
#include <random>
#include <string>
#include <thread>
#include <utility>
#include <vector>

#include "../../common/constants.h"
#include "../../common/protocol/game/game_operations.h"
#include "../../common/protocol/game/server_to_client/server_msg.h"
#include "../../common/queue.h"
#include "../../common/thread.h"
#include "../commands/command.h"
#include "common/protocol/game/client_to_server/client_msg.h"
#include "entity/entity.h"
#include "entity/entity_id_generator.h"
#include "entity/player/appearance.h"
#include "entity/player/player.h"
#include "inventory/inventory.h"
#include "map/game_map.h"
#include "map/runtime/runtime_map.h"
#include "map/zone_location.h"
#include "server/events/entity_event.h"
#include "server/events/zone_event.h"
#include "server/game/client_message_handler.h"
#include "server/game/entity/collision_checker.h"

#include "code_generator.h"
#include "configuration.h"
#include "game_result.h"
#include "world.h"

constexpr uint8_t MAX_SIZE_GAME = 4;
constexpr uint8_t MAX_ZONES = 4;

using ClientQueue = std::shared_ptr<Queue<ServerMessage>>;

using Client = std::pair<ClientQueue, Player>;

using Players = std::map<std::string, Client>;

using Entities = std::map<EntityID, Entity*>;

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
    friend class ClientMessageHandler;
    CollisionChecker collision_checker;


    std::vector<std::variant<ZoneEvent, EntityEvent>> events;

    std::atomic<uint64_t> total_ticks{0};
    std::atomic<int> minute_of_day{0};
    std::atomic<int> day_counting{1};
    std::mt19937 gen{std::random_device{}()};


    EntityIDGenerator id_generator;  // generador de ids por partida
    Players players;
    Entities all_entities;

    std::string name;          // game name
    std::string creator_name;  // name of the player that created the game
    std::optional<std::string> code;

    Inventory make_default_inventory();

    ZoneLocation default_location();

    uint32_t get_random_wallet_amount();

    PlayerInfo get_player_info(const std::string& name, const Player& player);

    void process_switched_zone(const std::string& name, Player& player);

    void process_map_subscribed(const std::string& name, Client& client);

    void broadcast(const ServerMessage& message, const std::function<bool(const Player&)>& filter);

    /* COMMANDS TO PROCESS  */

    // procesa el movimiento de un jugador
    void move(const std::string& name, const Direction& direction);

    void use_item(const std::string& name, const uint8_t slot_idx, const uint16_t x_tile_pos,
                  const uint16_t y_tile_pos);

    void interact_tile(const std::string& name, const uint16_t x_tile_pos,
                       const uint16_t y_tile_pos);

    void interact_entity(const std::string& name, const EntityID entity_id);

    void swap_slots(const std::string& name, const uint8_t slot_idx_1, const uint8_t slot_idx_2);

    void chest_transfer(const std::string& name, const uint16_t x_tile_pos,
                        const uint16_t y_tile_pos, const bool is_from_chest, const uint8_t slot_idx,
                        const uint8_t amount);

    void send_chat(const std::string& player_name, const std::string& text, const KindMessage& kind,
                   const std::optional<std::string>& recipient = std::nullopt);

    void give_gift();

    void answer_gift();

    void day_ok(const std::string& name);

    void donate_item(const std::string& name, const uint8_t slot_idx, const uint8_t amount);

    void donate_coins(const std::string& name, const uint32_t amount);

    void world_map(const std::string& name, const bool subscribe);

    void multiplayer_code(const std::string& name);

    void disconnect(const std::string& name);

    /* SENDERS */

    void send_welcome(const Player& player, ClientQueue client_queue);

    void send_zone_info(const ZoneLocation& location, ClientQueue client_queue);

    void send_zone_state(const ZoneLocation& location, ClientQueue client_queue);

    void send_entities_added(const ZoneLocation& location, ClientQueue client_queue);

    // manda el mensaje de bienvenida al jugador que se acaba de unir
    // en el mismo le manda todo lo necesario para el comienzo de renderizado
    void send_first_join(const Player& player, ClientQueue client_queue);

    void send_players_on_map(const Client& client);

    // manda a un cliente la información de todas la entidades de su zona, para que pueda
    // renderizarlas y saber sus posiciones
    void send_entities(const Client& client);

    void send_self_stats(const std::string& player_name);

    void send_snapshots();

    /* GENERAL ACTIONS TO GAME */

    void update_entities();

    void update_players();

    void notify_players();

    void process_commands();

    void advance_clock();

public:
    Game(const std::string& name, const std::string& creator_name, const GameMap& game_map,
         RuntimeMap&& run_map, CodeGenerator& code_generator, Configuration& configuration);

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

    uint8_t get_joined_players() const;

    // retorna un booleano que indica si no hay más jugadores conectados
    // toma mutex de jugadores, ya que pueden estarse conectando/desconectando
    bool no_players_connected();

    GameQueue get_game_queue() const;

    void tick();

    void run() override;

    ~Game() override;
};


#endif  // __GAME_H__
