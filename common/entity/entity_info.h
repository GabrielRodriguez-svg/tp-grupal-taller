#ifndef __ENTITY_INFO_H__
#define __ENTITY_INFO_H__

#include <cstdint>
#include <optional>
#include <string>
#include <utility>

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
    uint8_t flags;

    BaseEntityInfo(const EntityID& entity, const float x_position, const float y_position,
                   const Direction& direction, const EntityState& state, const uint8_t flags):
            entity(entity),
            x_position(x_position),
            y_position(y_position),
            direction(direction),
            state(state),
            flags(flags) {}
};

struct AllEntityInfo {
    EntityID entity;
    EntityKind kind;
    uint8_t sub_type;
    float x_position;
    float y_position;
    Direction direction;
    EntityState state;
    uint8_t flags;
    std::optional<PlayerInfo> player_info;
    std::optional<SlotInfo> slot_info;

    /* Constructor para entidades general */
    AllEntityInfo(const EntityID& entity, const EntityKind& kind, const uint8_t sub_type,
                  const float x_position, const float y_position, const Direction& direction,
                  const EntityState& state, const uint8_t flags):
            entity(entity),
            kind(kind),
            sub_type(sub_type),
            x_position(x_position),
            y_position(y_position),
            direction(direction),
            state(state),
            flags(flags) {}

    /* Constructor para entidades de tipo Jugador */
    AllEntityInfo(const EntityID& entity, const EntityKind& kind, const uint8_t sub_type,
                  const float x_position, const float y_position, const Direction& direction,
                  const EntityState& state, const uint8_t flags, PlayerInfo&& player_info):
            entity(entity),
            kind(kind),
            sub_type(sub_type),
            x_position(x_position),
            y_position(y_position),
            direction(direction),
            state(state),
            flags(flags),
            player_info(std::move(player_info)) {}

    /* Constructor para entidades de tipo item dropeado */
    AllEntityInfo(const EntityID& entity, const EntityKind& kind, const uint8_t sub_type,
                  const float x_position, const float y_position, const Direction& direction,
                  const EntityState& state, const uint8_t flags, SlotInfo&& slot_info):
            entity(entity),
            kind(kind),
            sub_type(sub_type),
            x_position(x_position),
            y_position(y_position),
            direction(direction),
            state(state),
            flags(flags),
            slot_info(std::move(slot_info)) {}
};


#endif  // __ENTITY_INFO_H__
