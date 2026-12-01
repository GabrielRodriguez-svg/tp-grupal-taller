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
#include <set>
#include <string>
#include <thread>
#include <utility>
#include <vector>

#include "../../common/constants.h"
#include "../../common/protocol/game/game_operations.h"
#include "../../common/protocol/game/server_to_client/server_msg.h"
#include "../../common/protocol/inventory/seed_type.h"
#include "../../common/queue.h"
#include "../../common/thread.h"
#include "../commands/command.h"
#include "common/protocol/game/client_to_server/client_msg.h"
#include "day/day_cycle.h"
#include "entity/entity.h"
#include "entity/entity_id_generator.h"
#include "entity/player/appearance.h"
#include "entity/player/player.h"
#include "inventory/inventory.h"
#include "map/game_map.h"
#include "map/runtime/runtime_map.h"
#include "map/zone_location.h"
#include "market/market.h"
#include "server/game/client_message_handler.h"
#include "server/game/community_center.h"
#include "server/game/entity/collision_checker.h"
#include "server/game/game_clock.h"
#include "server/game/persistence/saved_game.h"
#include "server/game/random_generator.h"

#include "code_generator.h"
#include "configuration.h"
#include "game_result.h"
#include "world.h"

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
    std::atomic<bool> failed{false};
    RandomGenerator& generator;
    CodeGenerator& code_generator;
    Configuration& configuration;
    GameClock clock;
    Market market;
    EntityIDGenerator id_generator;  // generador de ids por partida
    World world;
    CommunityCenter community_center;
    DayCycle day_cycle;
    bool day_end_notified = false;
    friend class ClientMessageHandler;
    CollisionChecker collision_checker;


    Players players;
    Entities all_entities;

    struct PendingGift {
        std::string sender;
        std::string recipient;
        uint8_t sender_slot;
        uint16_t amount;
        ItemInfo item;
    };
    struct PendingSeedReward {
        SeedType type;
        uint8_t amount;
    };
    std::map<uint16_t, PendingGift> pending_gifts;
    std::map<EntityID, std::vector<PendingSeedReward>> pending_seed_rewards;
    uint16_t next_gift_id = 1;
    std::map<EntityID, SubzoneID> active_skull_encounters;
    std::set<EntityID> damaged_during_skull_encounter;

    std::string game_name;     // game name
    std::string creator_name;  // name of the player that created the game
    std::optional<std::string> code;

    MapID map_id;
    std::function<void(const SavedGame&)> save_callback;

    SavedGame make_saved_game() const;

    void save_progress();

    Inventory make_default_inventory();

    ZoneLocation default_location();

    Position random_player_spawn_position();

    uint32_t get_random_wallet_amount();

    PlayerInfo get_player_info(const std::string& name, const Player& player);

    AllEntityInfo make_entity_info(const Entity& entity);

    void remove_dungeon_entities_from_snapshot(const ZoneLocation& location);

    void broadcast_player_added(const Player& player);

    void send_to(const std::string& name, ServerMessage&& msg);

    void process_switched_zone(const std::string& name, Player& player);

    void process_map_subscribed(const std::string& name, Client& client);

    void broadcast(const ServerMessage& message, const std::function<bool(const Player&)>& filter);

    void broadcast_center_state();

    void complete_center_set(SetType set);

    void retry_pending_seed_rewards();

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

    void give_gift(const std::string& name, const GiveGiftDTO& gift);

    void send_npc_command(const std::string& player_name, const std::string& text,
                          const std::optional<std::string>& merchant_name);

    void send_cheat(const std::string& player_name, const std::string& text);

    void answer_gift(const std::string& name, const AnswerGiftDTO& answer);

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
    void send_first_join(Player& player, ClientQueue client_queue);

    void update_unconscious_players();

    void check_day_end();

    void start_next_day();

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
         RuntimeMap&& run_map, CodeGenerator& code_generator, Configuration& configuration,
         RandomGenerator& generator);

    const std::string& get_name() const;

    void set_save_callback(std::function<void(const SavedGame&)> callback);

    // deja la partida como estaba cuando se guardo
    // se llama una sola vez antes de arrancar el hilo del juego
    void restore(const SavedGame& saved);

    uint8_t get_max() const;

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

    bool has_failed() const;

    void tick();

    void run() override;

    ~Game() override;
};


#endif  // __GAME_H__
