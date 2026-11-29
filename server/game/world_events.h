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

#include "common/entity/entity_info.h"
#include "common/entity/entity_removed_reason.h"
#include "common/map/tile_info.h"
#include "server/game/entity/rectangle.h"
#include "server/game/map/zone_location.h"

// #include "common/rectangle.h"

/*
 * Eventos que el World anota cuando algo cambia en el mundo.
 * El Game los vacia una vez por tick (World::take_events()) y, para cada uno,
 * manda el mensaje del protocolo que se indica en el comentario.
 *
 * Cada evento lleva la ubicacion (zona/subzona) para que el Game sepa a que
 * jugadores avisar (los que estan en esa misma ubicacion).
 */

// Aparecio una entidad (enemigo, animal, item en el suelo, trampa).
// Game -> ENTITY_ADDED(info) a los jugadores de `location`, y la agrega al indice.
struct EntitySpawnedEvent {
    ZoneLocation location;
    AllEntityInfo info;
};

// Desaparecio una entidad (murio, fue recogida, vendida).
// Game -> ENTITY_REMOVED(id, reason) a los jugadores de `location`, y la saca del indice.
struct EntityRemovedEvent {
    ZoneLocation location;
    EntityID id;
    EntityRemovedReason reason;
};

// Cambio el contenido o el estado de un tile (arar, plantar, regar, cosechar,
// crecimiento, NEEDS_WATER, mineral nuevo o extraido, decoracion colocada).
// Game -> agrupa todos los de la misma `location` en un solo TILES_CHANGED.
// Un tile vacio se manda con content_type 0 y flags 0 (ver protocolo).
struct TileChangedEvent {
    ZoneLocation location;
    TileRuntimeInfo tile;
};

// Una trampa se activo en este tick. NO viaja por el protocolo: el Game
// comprueba que jugadores de `location` estan dentro de `area` y aplica
// `damage` una sola vez por activacion.
struct TrapActivatedEvent {
    ZoneLocation location;
    Rectangle area;
    uint16_t damage;
};

using WorldEvent =
        std::variant<EntitySpawnedEvent, EntityRemovedEvent, TileChangedEvent, TrapActivatedEvent>;

using WorldEvents = std::vector<WorldEvent>;

#endif  // WORLD_EVENTS_H
