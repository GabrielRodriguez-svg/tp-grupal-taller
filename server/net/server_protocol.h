#ifndef __SERVER_PROTOCOL_H__
#define __SERVER_PROTOCOL_H__

#include <optional>
#include <string>
#include <utility>
#include <vector>

#include "../../common/constants.h"
#include "../../common/map/map_info.h"
#include "../../common/protocol.h"
#include "../../common/protocol/game_operations.h"
#include "../../common/protocol/lobby/appearance_dto.h"
#include "../../common/protocol/lobby/create_request.h"
#include "../../common/protocol/lobby/join_request.h"
#include "../../common/protocol/lobby/resume_request.h"
#include "../../common/request.h"
#include "../../common/snapshot.h"
#include "../game/game_info.h"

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

    // all game operations

    // por el momento desactivados
    // std::optional<GameOperation> recv_game_operation();

    // void send_snapshot(const Snapshot& snpt);
};

#endif  // __SERVER_PROTOCOL_H__
