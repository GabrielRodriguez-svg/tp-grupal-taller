#ifndef CLIENT_GAME_STATE_H_
#define CLIENT_GAME_STATE_H_

#include <cstdint>
#include <deque>
#include <map>
#include <optional>
#include <string>
#include <unordered_map>
#include <utility>
#include <vector>

#include "common/center_state/game_sets.h"
#include "common/entity/entity_state.h"
#include "common/map/tile_info.h"
#include "common/protocol/game/server_to_client/gift_offer.h"
#include "common/protocol/game/server_to_client/gift_result.h"
#include "common/protocol/game/server_to_client/server_msg.h"
#include "game/inventory.h"
#include "game/player_status.h"
#include "game/zone_renderer.h"

/*
    Lo que el cliente sabe del mundo según el servidor: la zona, las entidades con su posición y
    el estado del jugador local. Se actualiza aplicando cada mensaje recibido; el juego solo lo
    consulta para dibujar.
*/
class GameState {
private:
    static constexpr int PICK_RADIUS = ZoneRenderer::TILE_SIZE * 3 / 4;

    std::optional<ZoneRenderer> current_zone;
    std::optional<ZoneType> current_zone_type;
    std::unordered_map<EntityID, AllEntityInfo> entities;
    std::optional<EntityID> own_id;
    PlayerStatus player_status;
    Inventory player_inventory;
    std::optional<std::string> code;
    std::optional<DayEndedReason> day_end_reason;
    DayOkProgressDTO day_progress{0, 0};
    std::map<std::pair<uint16_t, uint16_t>, TileRuntimeInfo> runtime_tiles;
    std::deque<GiftOfferDTO> pending_gifts;
    std::map<SetType, bool> center_sets;
    std::optional<ChestContentDTO> opened_chest;
    std::optional<ServerOp::WorldMapDTO> world;
    std::vector<PlayerOnMap> players_on_map_list;

    // Estos mensajes no modifican el estado del mundo: los atiende Game directamente
    // (chat, resultado de acciones y fin de partida).
    void handle(const ChatMessageDTO&) {}
    void handle(const ActionResultDTO&) {}
    void handle(const GameCompletedDTO&) {}

    void handle(const WelcomeDTO& welcome);
    void handle(const ZoneInfoDTO& info);
    void handle(const ZoneStateDTO& state);
    void handle(const EntityAddedDTO& added);
    void handle(const EntityRemovedDTO& removed);
    void handle(const SnapshotDTO& snapshot);
    void handle(const ClockDTO& clock);
    void handle(const SelfStatsDTO& stats);
    void handle(const DayStartedDTO& started);
    void handle(const ServerOp::MultiplayerCodeDTO& code_message);
    void handle(const InventoryDTO& inventory);
    void handle(const DayEndedDTO& ended);
    void handle(const DayOkProgressDTO& progress);
    void handle(const TilesChangedDTO& msg);
    void handle(const GiftOfferDTO& offer);
    void handle(const GiftResultDTO& result);
    void handle(const CenterStateDTO& center);
    void handle(const ChestContentDTO& content);
    void handle(const ServerOp::WorldMapDTO& map);
    void handle(const PlayersOnMapDTO& players);
    void set_clock(uint16_t day, uint16_t minutes);
    void set_stats(uint16_t health, uint16_t max_health, uint16_t energy, uint16_t max_energy,
                   uint32_t coins);
    const AllEntityInfo* own_entity() const;
    void store_tile(const TileRuntimeInfo& tile);

public:
    GameState();

    static int to_pixels(float tiles);

    void apply(const ServerMessage& message);
    const std::optional<ZoneRenderer>& zone() const;
    const std::optional<ZoneType>& zone_type() const;
    const std::unordered_map<EntityID, AllEntityInfo>& all_entities() const;
    std::optional<EntityID> entity_at(int pixel_x, int pixel_y) const;
    std::optional<EntityID> player_at(int pixel_x, int pixel_y) const;
    std::optional<EntityID> player_id() const;
    bool has_own_entity() const;
    int player_x() const;
    int player_y() const;
    const PlayerStatus& status() const;
    const Inventory& inventory() const;
    const std::optional<std::string>& multiplayer_code() const;
    void select_slot(int slot);
    const std::optional<DayEndedReason>& day_ended() const;
    const DayOkProgressDTO& day_ok_progress() const;
    const std::map<std::pair<uint16_t, uint16_t>, TileRuntimeInfo>& dynamic_tiles() const;
    const GiftOfferDTO* pending_gift() const;
    void discard_pending_gift();
    bool is_set_completed(SetType set) const;
    bool own_walking() const;
    Direction own_direction() const;
    EntityState own_state() const;
    const std::optional<ChestContentDTO>& open_chest() const;
    void close_chest();
    const std::optional<ServerOp::WorldMapDTO>& world_map() const;
    const std::vector<PlayerOnMap>& players_on_map() const;
};

#endif  // CLIENT_GAME_STATE_H_
