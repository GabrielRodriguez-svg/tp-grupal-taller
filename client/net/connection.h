#ifndef CLIENT_CONNECTION_H_
#define CLIENT_CONNECTION_H_

#include <optional>
#include <string>
#include <vector>

#include "common/protocol/game/server_to_client/server_msg.h"
#include "common/queue.h"
#include "net/client_protocol.h"
#include "net/client_request.h"
#include "net/receiver.h"
#include "net/sender.h"

/*
    Conexión con el servidor. Se divide en dos fases:
    1. lobby: el hilo principal habla directamente con el servidor. (sincrónico)
    2. game: dos hilos, uno recibe mensajes del servidor y el otro envía requests. (asincrónico)
*/
class Connection {
private:
    Queue<ServerMessage> message_queue;
    Queue<ClientRequest> request_queue;
    ClientProtocol protocol;
    Receiver receiver;
    Sender sender;
    bool started;

    void shutdown();
    void close_protocol();
    void require_lobby_phase() const;

public:
    explicit Connection(Socket&& skt);

    void start();
    void stop();
    LobbyStatus create_game(const CreateRequestDTO& request, GameID& game_id);
    LobbyStatus resume_game(const ResumeRequestDTO& request);
    std::vector<GameEntry> list_games();
    std::vector<MapInfo> list_maps();
    LobbyStatus join_game(const JoinRequestDTO& request, GameID& game_id);
    LobbyStatus check_code(const std::string& code);
    void send_request(const ClientRequest& request);
    std::optional<ServerMessage> recv_message();

    Connection(const Connection&) = delete;
    Connection& operator=(const Connection&) = delete;

    Connection(Connection&&) = delete;
    Connection& operator=(Connection&&) = delete;

    ~Connection();
};

#endif  // CLIENT_CONNECTION_H_
