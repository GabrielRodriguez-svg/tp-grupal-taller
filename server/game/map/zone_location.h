#ifndef __ZONE_LOCATION_H__
#define __ZONE_LOCATION_H__

#include "../../../common/constants.h"
#include "../../../common/map/zone_type.h"

struct ZoneLocation {
    ZoneType zone;
    SubzoneID subzone;

    bool operator==(const ZoneLocation& other) const {
        return zone == other.zone && subzone == other.subzone;
    }
};

#endif  // __ZONE_LOCATION_H__
