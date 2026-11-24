#ifndef __SERVER_PROTOCOL_H__
#define __SERVER_PROTOCOL_H__

#include <optional>
#include <string>
#include <utility>
#include <vector>

#include "../../common/constants.h"
#include "../../common/map/map_info.h"
#include "../../common/protocol.h"
#include "../../common/protocol/game/game_info.h"
#include "../../common/protocol/game/game_operations.h"
#include "../../common/protocol/game/server_to_client/welcome.h"
#include "../../common/protocol/game/server_to_client/zone_info.h"
#include "../../common/protocol/game/server_to_client/zone_state.h"
#include "../../common/protocol/lobby/appearance_dto.h"
#include "../../common/protocol/lobby/create_request.h"
#include "../../common/protocol/lobby/join_request.h"
#include "../../common/protocol/lobby/resume_request.h"


class ServerProtocol: public SVYProtocol {
private:
    // all lobby operations

    AppearanceDTO recv_appearance_dto();

    // all game operations

public:
    explicit ServerProtocol(Socket&& skt);

    // lobby operations section

    std::optional<LobbyOperation> recv_lobby_operation();

    CreateRequestDTO recv_create_request();

    ResumeRequestDTO recv_resume_request();

    JoinRequestDTO recv_join_request();

    void send_maps_info(const std::vector<MapInfo>& maps);

    void send_games_info(const std::vector<GameInfo>& games);

    void send_lobby_status(const LobbyStatus& status);

    void send_game_id(const GameID& game_id);

    // all game operations

    std::optional<ClientOp::GameOperations> recv_game_operation();

    void send_zone_info(const ServerOp::ZoneInfoDTO& zone_info);

    void send_zone_state(const ServerOp::ZoneStateDTO& zone_state);

    void send_welcome(const ServerOp::WelcomeDTO& welcome);

    // void send_snapshot(const Snapshot& snpt);
};

#endif  // __SERVER_PROTOCOL_H__
