#include "community_center.h"

#include <algorithm>
#include <cstdint>
#include <map>
#include <optional>
#include <set>
#include <utility>
#include <vector>

#include "common/constants.h"
#include "common/entity/enemy_type.h"
#include "common/protocol/inventory/crop_type.h"
#include "common/protocol/inventory/item_info.h"
#include "common/protocol/inventory/item_type.h"
#include "common/protocol/inventory/ore_type.h"
#include "common/protocol/inventory/product_type.h"
#include "common/protocol/inventory/quality.h"

namespace {

constexpr SubzoneID LAST_SKELETON_STREAK_START =
        DUNGEON_LEVEL_COUNT - COMMUNITY_CENTER_SKELETON_ROOMS_REQUIRED + DUNGEON_FIRST_LEVEL;

bool crop_set_complete(const std::map<CropType, uint16_t>& donations) {
    return std::all_of(donations.begin(), donations.end(), [](const auto& entry) {
        return entry.second >= COMMUNITY_CENTER_CROPS_REQUIRED_PER_TYPE;
    });
}

bool metals_set_complete(const std::map<OreType, uint16_t>& donations) {
    return donations.at(OreType::COAL) >= COMMUNITY_CENTER_COAL_REQUIRED &&
           donations.at(OreType::LAPIS_LAZULI) >= COMMUNITY_CENTER_LAPIS_REQUIRED &&
           donations.at(OreType::SILVER) >= COMMUNITY_CENTER_SILVER_REQUIRED &&
           donations.at(OreType::GOLD) >= COMMUNITY_CENTER_GOLD_REQUIRED;
}

bool animal_set_complete(const std::map<ProductType, uint16_t>& donations) {
    return donations.at(ProductType::MILK) >= COMMUNITY_CENTER_MILK_REQUIRED &&
           donations.at(ProductType::EGG) >= COMMUNITY_CENTER_EGGS_REQUIRED;
}

std::optional<CropType> crop_type(uint8_t subtype) {
    switch (static_cast<CropType>(subtype)) {
        case CropType::STRAWBERRY:
            return CropType::STRAWBERRY;
        case CropType::GREEN_ONION:
            return CropType::GREEN_ONION;
        case CropType::POTATO:
            return CropType::POTATO;
        case CropType::PUMPKIN:
            return CropType::PUMPKIN;
    }
    return std::nullopt;
}

std::optional<OreType> ore_type(uint8_t subtype) {
    switch (static_cast<OreType>(subtype)) {
        case OreType::COAL:
            return OreType::COAL;
        case OreType::LAPIS_LAZULI:
            return OreType::LAPIS_LAZULI;
        case OreType::SILVER:
            return OreType::SILVER;
        case OreType::GOLD:
            return OreType::GOLD;
    }
    return std::nullopt;
}

std::optional<ProductType> product_type(uint8_t subtype) {
    switch (static_cast<ProductType>(subtype)) {
        case ProductType::MILK:
            return ProductType::MILK;
        case ProductType::EGG:
            return ProductType::EGG;
    }
    return std::nullopt;
}

uint16_t amount_required(SetType set, uint8_t subtype) {
    switch (set) {
        case SetType::CROP_SET:
            return COMMUNITY_CENTER_CROPS_REQUIRED_PER_TYPE;
        case SetType::METALS_SET:
            switch (static_cast<OreType>(subtype)) {
                case OreType::COAL:
                    return COMMUNITY_CENTER_COAL_REQUIRED;
                case OreType::LAPIS_LAZULI:
                    return COMMUNITY_CENTER_LAPIS_REQUIRED;
                case OreType::SILVER:
                    return COMMUNITY_CENTER_SILVER_REQUIRED;
                case OreType::GOLD:
                    return COMMUNITY_CENTER_GOLD_REQUIRED;
            }
            return 0;
        case SetType::ANIMAL_SET:
            return static_cast<ProductType>(subtype) == ProductType::MILK ?
                           COMMUNITY_CENTER_MILK_REQUIRED :
                           COMMUNITY_CENTER_EGGS_REQUIRED;
        case SetType::FIGHT_SET:
        case SetType::MONEY_SET:
            return 0;
    }
    return 0;
}

}  // namespace

CommunityCenter::CommunityCenter():
        completed_sets{{SetType::CROP_SET, false},
                       {SetType::METALS_SET, false},
                       {SetType::ANIMAL_SET, false},
                       {SetType::FIGHT_SET, false},
                       {SetType::MONEY_SET, false}},
        crop_donations{{CropType::STRAWBERRY, 0},
                       {CropType::GREEN_ONION, 0},
                       {CropType::POTATO, 0},
                       {CropType::PUMPKIN, 0}},
        metal_donations{{OreType::COAL, 0},
                        {OreType::LAPIS_LAZULI, 0},
                        {OreType::SILVER, 0},
                        {OreType::GOLD, 0}},
        animal_product_donations{{ProductType::MILK, 0}, {ProductType::EGG, 0}} {}

std::optional<ItemDonation> CommunityCenter::quote_item_donation(const ItemInfo& item,
                                                                 uint16_t requested_amount) const {
    if (requested_amount == 0) {
        return std::nullopt;
    }

    SetType set;
    uint16_t donated;
    uint8_t subtype = item.subtype;
    switch (static_cast<ItemType>(item.item_type)) {
        case ItemType::CROP: {
            const auto type = crop_type(item.subtype);
            if (!type || static_cast<Quality>(item.quality) < Quality::Incredible ||
                is_complete(SetType::CROP_SET)) {
                return std::nullopt;
            }
            set = SetType::CROP_SET;
            donated = crop_donations.at(*type);
            break;
        }
        case ItemType::ORE: {
            const auto type = ore_type(item.subtype);
            if (!type || is_complete(SetType::METALS_SET)) {
                return std::nullopt;
            }
            set = SetType::METALS_SET;
            donated = metal_donations.at(*type);
            break;
        }
        case ItemType::ANIMAL_PRODUCT: {
            const auto type = product_type(item.subtype);
            if (!type || is_complete(SetType::ANIMAL_SET)) {
                return std::nullopt;
            }
            set = SetType::ANIMAL_SET;
            donated = animal_product_donations.at(*type);
            break;
        }
        default:
            return std::nullopt;
    }

    const auto required = amount_required(set, subtype);
    if (donated >= required) {
        return std::nullopt;
    }
    return ItemDonation{.set = set,
                        .amount = static_cast<uint16_t>(
                                std::min<uint32_t>(requested_amount, required - donated))};
}

bool CommunityCenter::record_item_donation(const ItemInfo& item, uint16_t amount) {
    const auto quote = quote_item_donation(item, amount);
    if (!quote || quote->amount != amount) {
        return false;
    }

    switch (quote->set) {
        case SetType::CROP_SET:
            crop_donations.at(*crop_type(item.subtype)) += amount;
            break;
        case SetType::METALS_SET:
            metal_donations.at(*ore_type(item.subtype)) += amount;
            break;
        case SetType::ANIMAL_SET:
            animal_product_donations.at(*product_type(item.subtype)) += amount;
            break;
        case SetType::FIGHT_SET:
        case SetType::MONEY_SET:
            return false;
    }
    update_completion(quote->set);
    return true;
}

uint32_t CommunityCenter::remaining_coin_donation() const {
    return COMMUNITY_CENTER_COINS_REQUIRED - donated_coins;
}

bool CommunityCenter::record_coin_donation(uint16_t amount) {
    if (amount == 0 || is_complete(SetType::MONEY_SET) || amount > remaining_coin_donation()) {
        return false;
    }
    donated_coins += amount;
    update_completion(SetType::MONEY_SET);
    return true;
}

bool CommunityCenter::record_enemy_kill(EnemyType type, SubzoneID room, uint32_t group_id,
                                        EntityID entity_id) {
    if (is_complete(SetType::FIGHT_SET) || !counted_enemy_kills.insert(entity_id).second) {
        return false;
    }

    switch (type) {
        case EnemyType::SKELETON: {
            skeleton_rooms.insert(room);
            for (SubzoneID first = DUNGEON_FIRST_LEVEL; first <= LAST_SKELETON_STREAK_START;
                 ++first) {
                if (skeleton_rooms.contains(first) &&
                    skeleton_rooms.contains(first + COMMUNITY_CENTER_SKELETON_ROOM_STEP) &&
                    skeleton_rooms.contains(
                            first + COMMUNITY_CENTER_SKELETON_ROOM_STEP *
                                            (COMMUNITY_CENTER_SKELETON_ROOMS_REQUIRED - 1))) {
                    return update_completion(SetType::FIGHT_SET);
                }
            }
            return false;
        }
        case EnemyType::ORC:
            if (++orc_group_kills[group_id] >= COMMUNITY_CENTER_ORCS_REQUIRED) {
                return update_completion(SetType::FIGHT_SET);
            }
            return false;
        case EnemyType::FEMALE_VAMPIRE:
        case EnemyType::MALE_VAMPIRE:
            if (++vampire_pair_kills[group_id] >= COMMUNITY_CENTER_VAMPIRES_REQUIRED) {
                return update_completion(SetType::FIGHT_SET);
            }
            return false;
        case EnemyType::BLUE_SKULL:
        case EnemyType::GREEN_SKULL:
            return false;
    }
    return false;
}

bool CommunityCenter::record_skull_survival() {
    if (is_complete(SetType::FIGHT_SET)) {
        return false;
    }
    skull_survived = true;
    return update_completion(SetType::FIGHT_SET);
}

bool CommunityCenter::update_completion(SetType set) {
    if (completed_sets.at(set)) {
        return false;
    }
    bool complete = false;
    switch (set) {
        case SetType::CROP_SET:
            complete = crop_set_complete(crop_donations);
            break;
        case SetType::METALS_SET:
            complete = metals_set_complete(metal_donations);
            break;
        case SetType::ANIMAL_SET:
            complete = animal_set_complete(animal_product_donations);
            break;
        case SetType::FIGHT_SET: {
            const auto consecutive_skeletons = [&] {
                for (SubzoneID first = DUNGEON_FIRST_LEVEL; first <= LAST_SKELETON_STREAK_START;
                     ++first) {
                    if (skeleton_rooms.contains(first) &&
                        skeleton_rooms.contains(first + COMMUNITY_CENTER_SKELETON_ROOM_STEP) &&
                        skeleton_rooms.contains(
                                first + COMMUNITY_CENTER_SKELETON_ROOM_STEP *
                                                (COMMUNITY_CENTER_SKELETON_ROOMS_REQUIRED - 1))) {
                        return true;
                    }
                }
                return false;
            };
            const auto killed_vampire_pair = std::any_of(
                    vampire_pair_kills.begin(), vampire_pair_kills.end(), [](const auto& entry) {
                        return entry.second >= COMMUNITY_CENTER_VAMPIRES_REQUIRED;
                    });
            const auto killed_orc_group = std::any_of(
                    orc_group_kills.begin(), orc_group_kills.end(), [](const auto& entry) {
                        return entry.second >= COMMUNITY_CENTER_ORCS_REQUIRED;
                    });
            complete = skull_survived || consecutive_skeletons() || killed_vampire_pair ||
                       killed_orc_group;
            break;
        }
        case SetType::MONEY_SET:
            complete = donated_coins >= COMMUNITY_CENTER_COINS_REQUIRED;
            break;
    }
    completed_sets.at(set) = complete;
    return complete;
}

bool CommunityCenter::is_complete(SetType set) const { return completed_sets.at(set); }

bool CommunityCenter::all_sets_completed() const {
    return std::all_of(completed_sets.begin(), completed_sets.end(),
                       [](const auto& entry) { return entry.second; });
}

std::vector<std::pair<SetType, bool>> CommunityCenter::state() const {
    return {completed_sets.begin(), completed_sets.end()};
}


namespace {

// vuelve a poner lo donado de cada tipo
template <typename Type>
void restore_donations(const std::vector<SavedDonation>& saved,
                       std::map<Type, uint16_t>& donations) {
    for (const SavedDonation& donation: saved) {
        const auto entry = donations.find(static_cast<Type>(donation.subtype));
        if (entry != donations.end()) {
            entry->second = donation.amount;
        }
    }
}

template <typename Type>
std::vector<SavedDonation> export_donations(const std::map<Type, uint16_t>& donations) {
    std::vector<SavedDonation> saved;
    for (const auto& [type, amount]: donations) {
        saved.push_back(SavedDonation{static_cast<uint8_t>(type), amount});
    }
    return saved;
}

}  // namespace


SavedCenter CommunityCenter::export_progress() const {
    SavedCenter saved;
    for (const auto& [set, completed]: completed_sets) {
        if (completed) {
            saved.completed_sets.push_back(static_cast<uint8_t>(set));
        }
    }
    saved.crops = export_donations(crop_donations);
    saved.metals = export_donations(metal_donations);
    saved.animal_products = export_donations(animal_product_donations);
    for (const SubzoneID room: skeleton_rooms) {
        saved.skeleton_rooms.push_back(static_cast<uint8_t>(room));
    }
    saved.donated_coins = donated_coins;
    return saved;
}

void CommunityCenter::restore_progress(const SavedCenter& saved) {
    for (const uint8_t set: saved.completed_sets) {
        const auto entry = completed_sets.find(static_cast<SetType>(set));
        if (entry != completed_sets.end()) {
            entry->second = true;
        }
    }
    restore_donations(saved.crops, crop_donations);
    restore_donations(saved.metals, metal_donations);
    restore_donations(saved.animal_products, animal_product_donations);
    for (const uint8_t room: saved.skeleton_rooms) {
        skeleton_rooms.insert(static_cast<SubzoneID>(room));
    }
    donated_coins = saved.donated_coins;
}
