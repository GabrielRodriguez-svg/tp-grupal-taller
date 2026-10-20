#ifndef __GAME_H__
#define __GAME_H__

#include <cstdint>
#include <map>
#include <memory>
#include <mutex>
#include <string>
#include <utility>

#include "../../common/player_id.h"
#include "../../common/queue.h"
#include "../../common/request.h"
#include "../../common/snapshot.h"
#include "../../common/thread.h"
#include "../command.h"
#include "../player.h"

constexpr uint8_t MAX_SIZE_GAME = 4;
constexpr uint8_t MAX_ZONES = 4;

using ClientQueue = std::shared_ptr<Queue<Snapshot>>;
using Client = std::pair<ClientQueue, Player>;
using Players = std::map<PlayerId, Client>;

// shared ya que muchos clientes pueden apuntar a la misma queue
using GameQueue = std::shared_ptr<Queue<std::unique_ptr<Command>>>;


// game loop
class Game: public Thread {
private:
    std::mutex mutex;

    const std::string name;

    GameQueue receiver;
    Players players;

    const uint8_t max_size = MAX_SIZE_GAME;  // esto puede cambiarse igualmente


    // verifica, si no hay ningun jugador en la partida
    // durante el loop, deberia cerrar y guardar el ultimo estado
    bool is_empty() const;

public:
    uint8_t actual_players();

    void add_player(const PlayerId& id, ClientQueue client_queue);

    GameQueue get_game_queue() const;

    void run() override;

    ~Game() override;
};


#endif  // __GAME_H__
