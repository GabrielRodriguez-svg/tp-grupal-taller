#ifndef __RECEIVER_H__
#define __RECEIVER_H__

#include <memory>
#include <optional>
#include <string>
#include <utility>

#include "../../common/queue.h"
#include "../../common/thread.h"
#include "../commands/command.h"
#include "../commands/command_factory.h"
#include "../game/games_monitor.h"
#include "common/protocol/game/client_to_server/client_msg.h"
#include "common/protocol/game/game_operations.h"

#include "server_protocol.h"

using GameQueue = std::shared_ptr<Queue<ClientMessage>>;
using ClientQueue = std::shared_ptr<Queue<ServerMessage>>;

class Receiver: public Thread {
private:
    ServerProtocol& protocol;  // por referencia
    MapCatalog& catalog;
    GamesMonitor& monitor;


    GameQueue game_queue;  // esta queue se conecta/crea una vez se haya unido a una partida
    ClientQueue client_queue;
    Runnable& sender_thread;

    std::optional<std::string> player_name;

    bool joined;
    bool sender_started;

    // booleano que indica si el receiver ya se conectó con un game loop correspondiente
    bool is_joined() const;

    void leave_game();

    void join_game(GameQueue g_queue);

    void start_sender();

    void lobby_operation(const LobbyOperation& oper);

    void game_operation(const ClientOp::GameOperations& oper);

    void close_client_queue();

    void disconnect();

public:
    Receiver(ServerProtocol& protocol, MapCatalog& catalog, GamesMonitor& monitor,
             ClientQueue client_queue, Runnable& sender_thread);

    void run() override;

    ~Receiver() override;
};

#endif  // __RECEIVER_H__
