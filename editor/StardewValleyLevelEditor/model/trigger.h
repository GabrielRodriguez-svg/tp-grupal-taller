#ifndef TRIGGER_H
#define TRIGGER_H

#include "model/map_location.h"

// Stepping on `from` takes the player to `to`. In the zone files it's one entry of "triggers"
// inside the subzone of `from`
struct Trigger {
    MapLocation from;
    MapLocation to;
};

#endif  // TRIGGER_H
