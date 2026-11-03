#ifndef __TRIGGER_TARGET_H__
#define __TRIGGER_TARGET_H__

#include <cstdint>

#include "../../server/game/position.h"
#include "../map/zone_type.h"

using SubzoneID = uint8_t;

class TriggerTarget {
private:
    const ZoneType zone;
    const SubzoneID subzone;
    const Position pos;

public:
    TriggerTarget(const ZoneType& zone, const SubzoneID& subzone, const uint32_t x_pos,
                  const uint32_t y_pos);

    ZoneType get_zone() const;

    SubzoneID get_subzone() const;

    uint32_t get_x() const;

    uint32_t get_y() const;
};

#endif  // __TRIGGER_TARGET_H__
