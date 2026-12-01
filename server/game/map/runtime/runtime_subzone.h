#ifndef __RUNTIME_SUBZONE_H__
#define __RUNTIME_SUBZONE_H__

#include <map>
#include <memory>
#include <utility>
#include <variant>
#include <vector>

#include "../../../../common/map/tile_flags.h"
#include "../../../../common/map/tile_info.h"
#include "../entity_obstacle.h"
#include "../tile_position.h"
#include "common/protocol/game/game_operations.h"
#include "common/protocol/inventory/ore_type.h"
#include "server/game/entity/entity.h"
#include "server/game/entity/rectangle.h"
#include "server/game/inventory/chest.h"

#include "runtime_tile.h"


using TileContent = std::variant<std::monostate, Plant, PlacedDecoration, OreType, Chest>;

class RuntimeSubzone {
private:
    SubzoneID id;
    std::map<TilePosition, RuntimeTile> runtime_content;

    std::map<EntityID, Entity*> entities;


    RuntimeTile& get_tile(const TilePosition& position);
    const RuntimeTile& get_tile(const TilePosition& position) const;

public:
    RuntimeSubzone(const SubzoneID& subzone, std::map<TilePosition, RuntimeTile>&& runtime_content);

    void add_entity(EntityID id, Entity* entity_ptr);

    void remove_entity(EntityID id);


    std::vector<EntityObstacle> get_obstacle_hitboxes(const Rectangle& rectangle,
                                                      EntityID ignore_entity = 0) const;

    SubzoneID get_id() const;

    bool has_content(const TilePosition& position) const;

    // devolvemos el puntero al cofre ya que el mismo tiene operaciones que con un bool no alcanza
    Chest* get_chest(const TilePosition& position);

    const Chest* get_chest(const TilePosition& position) const;

    // info de un tile (para armar TileChangedEvent)
    TileRuntimeInfo get_tile_info(const TilePosition& position, int now) const;

    // info de los tiles con contenido o arados (para ZONE_STATE)
    std::vector<TileRuntimeInfo> get_tiles_info(int now) const;

    // ara el tile. Retorna true si lo aró, false si ya estaba arado
    bool till(const TilePosition& position);

    bool is_tilled(const TilePosition& position) const;

    // ubica contenido. False si el tile está ocupado, el contenido es vacío
    // o es una planta sobre un tile sin arar
    bool set_tile_content(const TilePosition& position, TileContent&& content);

    // quita el contenido. False si no había nada
    bool remove_tile_content(const TilePosition& position);

    bool damage_ore(const TilePosition& position, uint8_t required_hits);

    bool has_plant(const TilePosition& position) const;

    // riega si hay planta y lo necesita. True si la regó
    bool water_plant(const TilePosition& position, int now);

    // cosecha. nullptr si no hay planta; la quita si terminó su ciclo
    std::unique_ptr<Crop> harvest(const TilePosition& position, int now, double luck);

    std::vector<TileRuntimeInfo> update_plants(int now);  // por paso del minuto

    std::vector<TileRuntimeInfo> advance_day();  // avanza las plantas al comenzar el día

    std::vector<std::pair<const TilePosition*, const RuntimeTile*>> get_tiles() const;
};

#endif  // __RUNTIME_SUBZONE_H__
