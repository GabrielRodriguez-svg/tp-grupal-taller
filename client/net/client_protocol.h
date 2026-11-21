#ifndef CLIENT_PROTOCOL_H_
#define CLIENT_PROTOCOL_H_

#include <cstdint>
#include <string>
#include <vector>

#include "common/constants.h"
#include "common/map/map_info.h"
#include "common/protocol.h"
#include "common/protocol/appearance_dto.h"
#include "common/protocol/create_request.h"
#include "common/protocol/game/server_to_client/server_msg.h"
#include "common/protocol/join_request.h"
#include "common/protocol/lobby_protocol.h"
#include "common/protocol/resume_request.h"
#include "lobby/model/game_info.h"
#include "net/client_request.h"

class ClientProtocol: public SVYProtocol {
private:
    void send_operation(LobbyOperation operation);
    void send_appearance(const AppearanceDTO& appearance);
    LobbyStatus recv_status();

public:
    explicit ClientProtocol(Socket&& skt);

    // lobby operations
    std::vector<GameInfo> list_games();
    std::vector<MapInfo> list_maps();
    LobbyStatus create_game(const CreateRequestDTO& request, GameID& game_id);
    LobbyStatus join_game(const JoinRequestDTO& request, GameID& game_id);
    LobbyStatus resume_game(const ResumeRequestDTO& request);
    LobbyStatus check_code(const std::string& code);

    // game operations
    void send_request(const ClientRequest& request);
    ServerOp::ServerMessage recv_message();
};

#endif  // CLIENT_PROTOCOL_H_
