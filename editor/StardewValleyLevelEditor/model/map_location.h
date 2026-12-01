#ifndef MAP_LOCATION_H
#define MAP_LOCATION_H

#include <QPoint>

#include "core/zone_type.h"

// A point of the map: one tile of a subzone of a zone
struct MapLocation {
    ZoneType zone = ZoneType::Farm;
    int subZoneId = -1;
    QPoint tile;

    bool operator==(const MapLocation& other) const = default;
};

#endif  // MAP_LOCATION_H
