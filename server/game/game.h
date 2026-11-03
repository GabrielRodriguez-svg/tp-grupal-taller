#ifndef __GAME_H__
#define __GAME_H__

#include <atomic>
#include <cstdint>
#include <map>
#include <memory>
#include <mutex>
#include <optional>
#include <string>
#include <utility>

#include "../../common/code.h"
#include "../../common/player_id.h"
#include "../../common/queue.h"
#include "../../common/request.h"
#include "../../common/snapshot.h"
#include "../../common/thread.h"
#include "../commands/command.h"
#include "../player.h"
#include "map/game_map.h"

constexpr uint8_t MAX_SIZE_GAME = 4;
constexpr uint8_t MAX_ZONES = 4;

using ClientQueue = std::shared_ptr<Queue<Snapshot>>;
using Client = std::pair<ClientQueue, Player>;
using Players = std::map<PlayerID, Client>;
using AllPlayers = std::map<PlayerID, Player>;

// shared ya que muchos clientes pueden apuntar a la misma queue
using GameQueue = std::shared_ptr<Queue<std::shared_ptr<Command>>>;


// game loop
class Game: public Thread {
private:
    mutable std::mutex mutex;

    GameQueue receiver;

    std::atomic<uint64_t> total_ticks{0};
    std::atomic<int> minute_of_day{0};
    std::atomic<int> day_counting{1};

    Players players;         // jugadores activos
    AllPlayers all_players;  // todos los jugadores estén o no activos
    const GameMap& game_map;

    const std::string name;
    const uint8_t max_size = MAX_SIZE_GAME;  // esto puede cambiarse igualmente
    std::optional<Code> code;

    // se actualiza el estado de un jugador
    void update_player(const PlayerID& id, const Player& player);

    void process_commands();

    void advance_clock();

    void send_snapshots();

public:
    Game(const std::string& name, const uint8_t size, const GameMap& game_map);

    const std::string& get_name() const;

    uint8_t get_active() const;

    uint8_t get_max() const;

    uint64_t get_ticks() const;

    int get_minute_of_day() const;

    int get_day_counting() const;

    bool have_code() const;

    bool add_player(const PlayerID& id, ClientQueue client_queue);

    // retorna la cantidad de jugadores actuales luego de remover el jugador
    uint8_t remove_player(const PlayerID& id);

    GameQueue get_game_queue() const;

    void tick();

    void run() override;

    ~Game() override;
};


#endif  // __GAME_H__
