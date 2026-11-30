#ifndef WORLD_EVENTS_H
#define WORLD_EVENTS_H

#include <cstdint>
#include <utility>
#include <variant>
#include <vector>

// AJUSTAR: rutas de include segun tu proyecto.
// Tipos que se asumen existentes (los que ya usas en Game):
//   ZoneLocation          { zone, subzone }
//   EntityID
//   EntityRemovedReason   (LEFT_ZONE, DIED, DISCONNECTED, COLLECTED, SOLD)
//   AllEntityInfo         (el mismo que recibe EntityAddedDTO)
//   TileInfo              (tile_x, tile_y, content_type, sub_type, grow_state, flags)
//   Rectangle             (hitbox / area)

#include "common/constants.h"
#include "common/entity/enemy_type.h"
#include "common/entity/entity_info.h"
#include "common/entity/entity_removed_reason.h"
#include "common/map/tile_info.h"
#include "common/protocol/game/game_operations.h"
#include "server/game/entity/rectangle.h"
#include "server/game/map/zone_location.h"

struct EntitySpawnedEvent {
    ZoneLocation location;
    AllEntityInfo info;
};

struct EntityRemovedEvent {
    ZoneLocation location;
    EntityID id;
    EntityRemovedReason reason;
};

struct TileChangedEvent {
    ZoneLocation location;
    TileRuntimeInfo tile;
};

struct TrapActivatedEvent {
    ZoneLocation location;
    Rectangle area;
    uint16_t damage;
};

struct EnemyKilledEvent {
    EntityID id;
    EnemyType type;
    SubzoneID room;
    uint32_t group_id;
};

struct EnemyDamageEvent {
    EntityID player_id;
    SubzoneID room;
};

using WorldEvent = std::variant<EntitySpawnedEvent, EntityRemovedEvent, TileChangedEvent,
                                TrapActivatedEvent, EnemyKilledEvent, EnemyDamageEvent>;

using WorldEvents = std::vector<WorldEvent>;

#endif  // WORLD_EVENTS_H
