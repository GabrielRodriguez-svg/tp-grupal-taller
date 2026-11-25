#ifndef __ENTITY_INFO_H__
#define __ENTITY_INFO_H__

#include <cstdint>
#include <optional>
#include <string>
#include <utility>

#include "common/entity/entity_flags.h"
#include "common/entity/entity_kind.h"
#include "common/entity/entity_state.h"
#include "common/protocol/game/direction.h"
#include "common/protocol/game/game_operations.h"
#include "common/protocol/inventory/item_info.h"
#include "common/protocol/lobby/appearance_dto.h"


struct PlayerInfo {
    std::string name;
    AppearanceDTO appear_dto;

    PlayerInfo(const std::string& name, AppearanceDTO&& appear_dto):
            name(name), appear_dto(std::move(appear_dto)) {}
};

struct BaseEntityInfo {
    EntityID entity;
    float x_position;
    float y_position;
    Direction direction;
    EntityState state;
    EntityFlags flags;
};

struct AllEntityInfo {
    EntityID entity;
    EntityKind kind;
    uint8_t sub_type;
    float x_position;
    float y_position;
    Direction direction;
    EntityState state;
    EntityFlags flags;
    std::optional<PlayerInfo> player_info;
    std::optional<SlotInfo> slot_info;
};


#endif  // __ENTITY_INFO_H__
