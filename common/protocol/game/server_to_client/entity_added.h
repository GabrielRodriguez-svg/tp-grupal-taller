#ifndef __ENTITY_ADDED_H__
#define __ENTITY_ADDED_H__

#include <cmath>
#include <cstdint>
#include <string>
#include <utility>

#include "../../../entity/entity_kind.h"
#include "../../../entity/entity_state.h"
#include "../../lobby/appearance_dto.h"
#include "../direction.h"
#include "../game_operations.h"

struct EntityAddedDTO {
    EntityID entity;
    EntityKind kind;
    uint8_t subtype;
    float x_pos;
    float y_pos;
    Direction direction;
    EntityState state;
    uint8_t flags;

    EntityAddedDTO(const EntityID& entity, const EntityKind& kind, const uint8_t& subtype,
                   const float x_pos, const float y_pos, const Direction& dir,
                   const EntityState& state, const uint8_t& flags):
            entity(entity),
            kind(kind),
            subtype(subtype),
            x_pos(x_pos),
            y_pos(y_pos),
            direction(dir),
            state(state),
            flags(flags) {}
};

struct PlayerAddedDTO: EntityAddedDTO {
    std::string name;
    AppearanceDTO appearance;

    PlayerAddedDTO(const EntityID& entity, const EntityKind& kind, const uint8_t& subtype,
                   const float x_pos, const float y_pos, const Direction& dir,
                   const EntityState& state, const uint8_t& flags, const std::string& name,
                   AppearanceDTO&& appear):
            EntityAddedDTO(entity, kind, subtype, x_pos, y_pos, dir, state, flags),
            name(name),
            appearance(std::move(appear)) {}
};

#endif  // __ENTITY_ADDED_H__
