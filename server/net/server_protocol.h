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
#include "../../common/protocol/game/server_to_client/zone_info.h"
#include "../../common/protocol/game/server_to_client/zone_state.h"
#include "../../common/protocol/lobby/appearance_dto.h"
#include "../../common/protocol/lobby/create_request.h"
#include "../../common/protocol/lobby/join_request.h"
#include "../../common/protocol/lobby/resume_request.h"
#include "common/protocol/game/client_to_server/chest_transfer.h"
#include "common/protocol/game/client_to_server/day_ok.h"
#include "common/protocol/game/client_to_server/donate_coins.h"
#include "common/protocol/game/client_to_server/donate_item.h"
#include "common/protocol/game/client_to_server/interact_entity.h"
#include "common/protocol/game/client_to_server/interact_tile.h"
#include "common/protocol/game/client_to_server/move.h"
#include "common/protocol/game/client_to_server/multiplayer_code.h"
#include "common/protocol/game/client_to_server/send_chat.h"
#include "common/protocol/game/client_to_server/swap_slots.h"
#include "common/protocol/game/client_to_server/use_item.h"
#include "common/protocol/game/client_to_server/world_map.h"
#include "common/protocol/game/server_to_client/welcome.h"


class ServerProtocol: public SVYProtocol {
private:
    // all lobby operations

    AppearanceDTO recv_appearance_dto();

    // all game operations

    void send_operation(const ServerOp::GameOperations& operation);

public:
    explicit ServerProtocol(Socket&& skt);

    /*

        LOBBY OPERATIONS

    */

    std::optional<LobbyOperation> recv_lobby_operation();

    CreateRequestDTO recv_create_request();

    ResumeRequestDTO recv_resume_request();

    JoinRequestDTO recv_join_request();

    void send_maps_info(const std::vector<MapInfo>& maps);

    void send_games_info(const std::vector<GameInfo>& games);

    void send_lobby_status(const LobbyStatus& status);

    void send_game_id(const GameID& game_id);

    /*

        GAME OPERATIONS

    */

    /* CLIENT -> SERVER */

    std::optional<ClientOp::GameOperations> recv_game_operation();

    MoveDTO recv_move_request();

    UseItemDTO recv_use_item_request();

    InteractTileDTO recv_interact_tile_request();

    InteractEntityDTO recv_interact_entity_request();

    SwapSlotsDTO recv_swap_slots_request();

    ChestTransferDTO recv_chest_transfer_request();

    // sea request o response, le está avisando al server que vió el fin del día
    DayOkDTO recv_day_ok_response();

    DonateItemDTO recv_donate_item_request();

    DonateCoinsDTO recv_donate_coins_request();

    ClientOp::WorldMapDTO recv_world_map_request();

    ClientOp::MultiplayerCodeDTO recv_multiplayer_code_request();

    SendChatDTO recv_send_chat_request();

    /* SERVER -> CLIENT */

    void send_welcome(const WelcomeDTO& welcome);

    void send_zone_info(const ZoneInfoDTO& zone_info);

    void send_zone_state(const ZoneStateDTO& zone_state);

    // void send_snapshot(const Snapshot& snpt);
};

#endif  // __SERVER_PROTOCOL_H__
