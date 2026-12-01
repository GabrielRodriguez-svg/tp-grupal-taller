#ifndef __SERVER_PROTOCOL_H__
#define __SERVER_PROTOCOL_H__

#include <algorithm>
#include <cmath>
#include <cstdint>
#include <memory>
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
#include "common/map/layer_info.h"
#include "common/map/tile_info.h"
#include "common/protocol/game/client_to_server/answer_gift.h"
#include "common/protocol/game/client_to_server/chest_transfer.h"
#include "common/protocol/game/client_to_server/day_ok.h"
#include "common/protocol/game/client_to_server/donate_coins.h"
#include "common/protocol/game/client_to_server/donate_item.h"
#include "common/protocol/game/client_to_server/give_gift.h"
#include "common/protocol/game/client_to_server/interact_entity.h"
#include "common/protocol/game/client_to_server/interact_tile.h"
#include "common/protocol/game/client_to_server/leave_game.h"
#include "common/protocol/game/client_to_server/move.h"
#include "common/protocol/game/client_to_server/multiplayer_code.h"
#include "common/protocol/game/client_to_server/send_chat.h"
#include "common/protocol/game/client_to_server/swap_slots.h"
#include "common/protocol/game/client_to_server/use_item.h"
#include "common/protocol/game/client_to_server/world_map.h"
#include "common/protocol/game/server_to_client/action_result.h"
#include "common/protocol/game/server_to_client/center_state.h"
#include "common/protocol/game/server_to_client/chat_message.h"
#include "common/protocol/game/server_to_client/chest_content.h"
#include "common/protocol/game/server_to_client/clock.h"
#include "common/protocol/game/server_to_client/day_ended.h"
#include "common/protocol/game/server_to_client/day_ok_progress.h"
#include "common/protocol/game/server_to_client/day_started.h"
#include "common/protocol/game/server_to_client/entity_added.h"
#include "common/protocol/game/server_to_client/entity_removed.h"
#include "common/protocol/game/server_to_client/gift_offer.h"
#include "common/protocol/game/server_to_client/gift_result.h"
#include "common/protocol/game/server_to_client/inventory_dto.h"
#include "common/protocol/game/server_to_client/multiplayer_code.h"
#include "common/protocol/game/server_to_client/players_on_map.h"
#include "common/protocol/game/server_to_client/self_stats.h"
#include "common/protocol/game/server_to_client/snapshot.h"
#include "common/protocol/game/server_to_client/tiles_changed.h"
#include "common/protocol/game/server_to_client/welcome.h"
#include "common/protocol/game/server_to_client/world_map.h"
#include "common/protocol/inventory/item_info.h"
#include "common/protocol/lobby/check_code.h"
#include "common/protocol/lobby/color.h"

constexpr float POSITION_SCALE = 16.0f;  // 1/16 de tile = 1 px

class ServerProtocol: public SVYProtocol {
private:
    uint16_t encode_position(float tiles);

    // all lobby operations

    AppearanceDTO recv_appearance_dto();

    // all game operations

    void send_runtime_tiles(const std::vector<TileRuntimeInfo>& runtime_tiles);

    void send_layers(const std::vector<LayerInfo>& layers);

    void send_color(const Color& color);

    void send_appearance_dto(const AppearanceDTO& appear_dto);

    void send_operation(const ServerOp::GameOperations& operation);

    void send_slot(const SlotInfo& slot);

    void send_slots(const std::vector<SlotInfo>& slots);

public:
    explicit ServerProtocol(Socket&& skt);
    explicit ServerProtocol(std::unique_ptr<ByteStream> stream);

    void shutdown();

    /*

        LOBBY OPERATIONS

    */

    std::optional<LobbyOperation> recv_lobby_operation();

    CreateRequestDTO recv_create_request();

    ResumeRequestDTO recv_resume_request();

    JoinRequestDTO recv_join_request();

    CheckCodeDTO recv_check_code();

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

    SendChatDTO recv_send_chat_request();

    GiveGiftDTO recv_give_gift_request();

    AnswerGiftDTO recv_answer_gift_request();

    // sea request o response, le está avisando al server que vió el fin del día
    DayOkDTO recv_day_ok_response();

    DonateItemDTO recv_donate_item_request();

    DonateCoinsDTO recv_donate_coins_request();

    ClientOp::WorldMapDTO recv_world_map_request();

    ClientOp::MultiplayerCodeDTO recv_multiplayer_code_request();

    LeaveGameDTO recv_leave_game_request();

    /* SERVER -> CLIENT */

    /* MAP */

    void send_welcome(const WelcomeDTO& welcome);

    void send_zone_info(const ZoneInfoDTO& zone_info);

    void send_zone_state(const ZoneStateDTO& zone_state);

    void send_tiles_changed(const TilesChangedDTO& tiles_changed);

    void send_world_map(const ServerOp::WorldMapDTO& world_map);

    /* ENTITIES */

    void send_entity_added(const EntityAddedDTO& entity_added);

    void send_entity_removed(const EntityRemovedDTO& entity_removed);

    void send_snapshot(const SnapshotDTO& snpt);

    /* PLAYER */

    void send_self_stats(const SelfStatsDTO& self_stats);

    void send_inventory(const InventoryDTO& inventory);

    void send_chest_content(const ChestContentDTO& chest_content);

    void send_clock(const ClockDTO& clock);

    /* DAY */

    void send_day_ended(const DayEndedDTO& day_ended);

    void send_day_ok_progress(const DayOkProgressDTO& day_ok_progress);

    void send_day_started(const DayStartedDTO& day_started);

    /* SOCIAL */

    void send_chat_message(const ChatMessageDTO& chat_message);

    void send_gift_offer(const GiftOfferDTO& gift_offer);

    void send_gift_result(const GiftResultDTO& gift_result);

    /* CENTER AND WORLD */

    void send_player_on_map(const PlayersOnMapDTO& players);

    void send_center_state(const CenterStateDTO& center_state);

    void send_game_completed();

    void send_multiplayer_code(const ServerOp::MultiplayerCodeDTO& multiplayer_code);

    /* ERROR */

    void send_action_result(const ActionResultDTO& action_result);
};

#endif  // __SERVER_PROTOCOL_H__
