#ifndef __RUNTIME_SUBZONE_H__
#define __RUNTIME_SUBZONE_H__

#include <map>
#include <memory>
#include <utility>
#include <variant>
#include <vector>

#include "../../../../common/map/tile_flags.h"
#include "../../../../common/map/tile_info.h"
#include "../tile_position.h"
#include "common/protocol/inventory/ore_type.h"
#include "server/game/inventory/chest.h"

#include "runtime_tile.h"

using TileContent = std::variant<std::monostate, Plant, PlacedDecoration, OreType, Chest>;

class RuntimeSubzone {
private:
    SubzoneID id;
    std::map<TilePosition, RuntimeTile> runtime_content;

    RuntimeTile& get_tile(const TilePosition& position);
    const RuntimeTile& get_tile(const TilePosition& position) const;

public:
    RuntimeSubzone(const SubzoneID& subzone, std::map<TilePosition, RuntimeTile>&& runtime_content);

    // ---- identidad ----
    SubzoneID get_id() const;

    // ---- info para el protocolo y los eventos ----
    // info de un tile (para armar TileChangedEvent)
    TileRuntimeInfo get_tile_info(const TilePosition& position, int now) const;

    // info de los tiles con contenido o arados (para ZONE_STATE)
    std::vector<TileRuntimeInfo> get_tiles_info(int now) const;

    // ---- terreno y contenido ----
    // ara el tile. Retorna true si lo aró, false si ya estaba arado
    bool till(const TilePosition& position);

    bool is_tilled(const TilePosition& position) const;

    // ubica contenido. False si el tile está ocupado, el contenido es vacío
    // o es una planta sobre un tile sin arar
    bool set_tile_content(const TilePosition& position, TileContent&& content);

    // quita el contenido. False si no había nada
    bool remove_tile_content(const TilePosition& position);

    // ---- plantas ----
    bool has_plant(const TilePosition& position) const;

    // riega si hay planta y lo necesita. True si la regó
    bool water_plant(const TilePosition& position, int now);

    // cosecha. nullptr si no hay planta; la quita si terminó su ciclo
    std::unique_ptr<Crop> harvest(const TilePosition& position, int now, double luck);

    // NUEVOS: devuelven los tiles cuyo estado cambió
    std::vector<TileRuntimeInfo> update_plants(int now);  // por paso del minuto
    std::vector<TileRuntimeInfo> advance_day();           // al empezar el día

    // ---- guardado ---- (solo si el SaveManager lo usa)
    std::vector<std::pair<const TilePosition*, const RuntimeTile*>> get_tiles() const;
};

#endif  // __RUNTIME_SUBZONE_H__
