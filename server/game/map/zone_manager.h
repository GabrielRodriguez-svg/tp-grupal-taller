#ifndef __ZONE_MANAGER_H__
#define __ZONE_MANAGER_H__

#include <map>
#include <utility>

#include "zone.h"
#include "zone_type.h"


using Level = uint8_t;
using Identifier = std::pair<ZoneType, Level>;

constexpr uint8_t NO_LEVEL = 0;

class ZoneManager {
private:
    std::map<Identifier, Zone> zones;

public:
    explicit ZoneManager(std::map<Identifier, Zone>&& zones);

    const Zone& get_zone(const ZoneType& type, const Level& level) const;
};

#endif  // __ZONE_MANAGER_H__
