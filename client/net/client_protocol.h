#ifndef CLIENT_PROTOCOL_H_
#define CLIENT_PROTOCOL_H_

#include <cstdint>
#include <memory>
#include <string>
#include <vector>

#include "common/constants.h"
#include "common/map/map_info.h"
#include "common/protocol.h"
#include "common/protocol/game/server_to_client/server_msg.h"
#include "common/protocol/lobby/appearance_dto.h"
#include "common/protocol/lobby/create_request.h"
#include "common/protocol/lobby/join_request.h"
#include "common/protocol/lobby/lobby_protocol.h"
#include "common/protocol/lobby/resume_request.h"
#include "lobby/model/game_info.h"
#include "net/client_request.h"

class ClientProtocol: public SVYProtocol {
private:
    static constexpr float POSITION_SCALE = 16.0f;
    /*

        LOBBY OPERATIONS

    */
    void send_operation(LobbyOperation operation);
    void send_color(const Color& color);
    void send_appearance(const AppearanceDTO& appearance);
    LobbyStatus recv_status();

    /*

        GAME OPERATIONS

    */
    void send_operation(const ClientOp::GameOperations& operation);
    float recv_position();
    SlotInfo recv_slot();
    std::vector<SlotInfo> recv_slots();
    AppearanceDTO recv_appearance();
    EntityAddedDTO recv_entity_added();
    SnapshotDTO recv_snapshot();
    ChestContentDTO recv_chest_content();
    GiftOfferDTO recv_gift_offer();
    ZoneInfoDTO recv_zone_info();
    std::vector<TileRuntimeInfo> recv_tiles();
    ZoneStateDTO recv_zone_state();
    ClockDTO recv_clock();
    SelfStatsDTO recv_self_stats();
    EntityRemovedDTO recv_entity_removed();
    DayOkProgressDTO recv_day_ok_progress();
    ServerOp::MultiplayerCodeDTO recv_multiplayer_code();
    ActionResultDTO recv_action_result();
    CenterStateDTO recv_center_state();
    ChatMessageDTO recv_chat_message();
    GiftResultDTO recv_gift_result();
    std::vector<LayerInfo> recv_layers(size_t tiles_per_layer);
    ServerOp::WorldMapDTO recv_world_map();
    PlayersOnMapDTO recv_players_on_map();
    void write_request(const MoveDTO& move);
    void write_request(const UseItemDTO& use);
    void write_request(const InteractTileDTO& interact);
    void write_request(const InteractEntityDTO& interact);
    void write_request(const SwapSlotsDTO& swap);
    void write_request(const ChestTransferDTO& transfer);
    void write_request(const SendChatDTO& chat);
    void write_request(const GiveGiftDTO& gift);
    void write_request(const AnswerGiftDTO& answer);
    void write_request(const DayOkDTO& day_ok);
    void write_request(const DonateItemDTO& donation);
    void write_request(const DonateCoinsDTO& donation);
    void write_request(const ClientOp::WorldMapDTO& map);
    void write_request(const ClientOp::MultiplayerCodeDTO& code);
    void write_request(const LeaveGameDTO& leave);
    void write_request(const std::monostate& empty);

public:
    explicit ClientProtocol(Socket&& skt);
    explicit ClientProtocol(std::unique_ptr<ByteStream> stream);

    /*

        LOBBY OPERATIONS

    */
    std::vector<GameEntry> list_games();
    std::vector<MapInfo> list_maps();
    LobbyStatus create_game(const CreateRequestDTO& request, GameID& game_id);
    LobbyStatus join_game(const JoinRequestDTO& request, GameID& game_id);
    LobbyStatus resume_game(const ResumeRequestDTO& request);
    LobbyStatus check_code(const std::string& code);

    /*

        GAME OPERATIONS

    */
    void send_request(const ClientRequest& request);
    ServerMessage recv_message();
};

#endif  // CLIENT_PROTOCOL_H_
