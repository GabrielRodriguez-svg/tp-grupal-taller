#ifndef __ZONE_H__
#define __ZONE_H__

#include <cstdint>
#include <map>
#include <utility>
#include <vector>

#include "../../../common/map/layer_type.h"
#include "../../../common/map/tile_type.h"
#include "../../../common/map/zone_type.h"

#include "dimension.h"
#include "layer.h"
#include "layer_manager.h"
#include "subzone.h"
#include "tile.h"

using SubzoneID = uint8_t;

class Zone {
private:
    ZoneType type;
    std::map<SubzoneID, SubZone> subzones;

public:
    Zone(const ZoneType type, std::map<SubzoneID, SubZone>&& sub_zones);


    ZoneType get_type() const;

    const Dimension& get_dimensions() const;

    const Dimension& get_dimensions(const SubzoneID& subzone_id) const;

    const SubZone& get_subzone(const SubzoneID& subzone_id) const;

    std::vector<const SubZone*> get_all_subzones() const;

    // retorna un booleano que indica si dado un x e y de la posición en tiles
    // el mismo está en el rango de las dimensiones
    bool is_in_range(const uint16_t x, const uint16_t y) const;

    bool is_in_range(const SubzoneID& subzone_id, const uint16_t x, const uint16_t y) const;

    // retorna todos los tiles de una subzona;
    // interamente llama a get_all_tiles con subzona = 0
    std::vector<LayerInfo> get_all_tiles() const;

    // retorna todos los tiles de la subzona consultada
    std::vector<LayerInfo> get_all_tiles(const SubzoneID& subzone) const;

    const Tile& get_tile(const SubzoneID& subzone_id, const LayerType type, const uint32_t x,
                         const uint32_t y) const;
};

#endif  // __ZONE_H__
