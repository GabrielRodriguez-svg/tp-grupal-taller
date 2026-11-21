#ifndef __TRIGGER_TARGET_H__
#define __TRIGGER_TARGET_H__

#include <cstdint>
#include <utility>

#include "../../server/game/map/tile_position.h"
#include "../constants.h"
#include "../map/zone_type.h"

class TriggerTarget {
private:
    ZoneType zone;
    SubzoneID subzone;
    TilePosition pos;

public:
    TriggerTarget(const ZoneType& zone, const SubzoneID& subzone, TilePosition&& position);

    ZoneType get_zone() const;

    SubzoneID get_subzone() const;

    uint16_t get_x() const;

    uint16_t get_y() const;
};

#endif  // __TRIGGER_TARGET_H__
