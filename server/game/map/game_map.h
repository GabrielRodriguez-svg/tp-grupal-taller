#ifndef __GAME_MAP_H__
#define __GAME_MAP_H__

#include <cstdint>
#include <map>
#include <string>
#include <utility>
#include <vector>

#include "../../../common/map/map_info.h"
#include "../../../common/map/tile_info.h"
#include "../../../common/map/zone_type.h"
#include "common/constants.h"
#include "common/loader/trigger_target.h"
#include "server/game/map/tile_position.h"

#include "zone.h"
#include "zone_manager.h"

class GameMap {
private:
    MapID id;
    std::string name;
    ZoneManager manager;

public:
    explicit GameMap(const uint16_t id, const std::string& name, std::map<ZoneType, Zone>&& zones);

    const MapID& get_id() const;

    const std::string& get_name() const;

    const Zone& get_zone(const ZoneType& type) const;

    std::vector<const Zone*> get_all_zones() const;

    // retorna la informacion estática de cada tile de la zona recibida por parámetro
    // internamente llama a get_tiles_info con subzone = 0.
    std::vector<LayerInfo> get_layers_info(const ZoneType& zone) const;

    // retorna la información estática de cada layer de la zona y subzona recibida
    // por parámetro (incluye los tiles de cada capa de la subzona).
    std::vector<LayerInfo> get_layers_info(const ZoneType& zone, const SubzoneID& id) const;

    const TriggerTarget& get_trigger_target(const ZoneType& zone, const SubzoneID& subzone,
                                            const TilePosition& position) const;

    bool has_trigger(const ZoneType& zone, const SubzoneID& subzone,
                     const TilePosition& position) const;

    bool is_near_to_trigger(const ZoneType& zone, const SubzoneID& subzone,
                            const TilePosition& position) const;
};

#endif  // __GAME_MAP_H__
