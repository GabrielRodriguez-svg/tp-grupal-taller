#ifndef __ZONE_EVENT_H__
#define __ZONE_EVENT_H__

#include <string>

#include "server/game/entity/player/player.h"
#include "server/game/map/zone_location.h"

struct ZoneEvent {
    enum class Type { PLAYER_LEFT, PLAYER_JOINED };

    Type type;
    std::string player_name;
    Player* player;
    ZoneLocation location;
};

#endif  // __ZONE_EVENT_H__
