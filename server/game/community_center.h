#ifndef SERVER_GAME_COMMUNITY_CENTER_H
#define SERVER_GAME_COMMUNITY_CENTER_H

#include <cstdint>
#include <map>
#include <optional>
#include <set>
#include <utility>
#include <vector>

#include "common/center_state/game_sets.h"
#include "common/constants.h"
#include "common/entity/enemy_type.h"
#include "common/protocol/game/game_operations.h"
#include "common/protocol/inventory/crop_type.h"
#include "common/protocol/inventory/item_info.h"
#include "common/protocol/inventory/ore_type.h"
#include "common/protocol/inventory/product_type.h"
#include "server/game/persistence/saved_game.h"

struct ItemDonation {
    SetType set;
    uint16_t amount;
};

class CommunityCenter {
private:
    std::map<SetType, bool> completed_sets;
    std::map<CropType, uint16_t> crop_donations;
    std::map<OreType, uint16_t> metal_donations;
    std::map<ProductType, uint16_t> animal_product_donations;
    std::set<SubzoneID> skeleton_rooms;
    std::set<EntityID> counted_enemy_kills;
    std::map<uint32_t, uint8_t> vampire_pair_kills;
    std::map<uint32_t, uint8_t> orc_group_kills;
    uint32_t donated_coins = 0;
    bool skull_survived = false;

    bool update_completion(SetType set);

public:
    CommunityCenter();

    std::optional<ItemDonation> quote_item_donation(const ItemInfo& item,
                                                    uint16_t requested_amount) const;

    bool record_item_donation(const ItemInfo& item, uint16_t amount);

    uint32_t remaining_coin_donation() const;

    bool record_coin_donation(uint16_t amount);

    bool record_enemy_kill(EnemyType type, SubzoneID room, uint32_t group_id, EntityID entity_id);

    bool record_skull_survival();

    bool is_complete(SetType set) const;

    bool all_sets_completed() const;

    std::vector<std::pair<SetType, bool>> state() const;

    // el progreso que se guarda
    SavedCenter export_progress() const;

    // vuelve a dejar el centro como estaba cuando se guardó
    void restore_progress(const SavedCenter& saved);

};

#endif  // SERVER_GAME_COMMUNITY_CENTER_H
