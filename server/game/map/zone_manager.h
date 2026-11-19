#ifndef __ZONE_MANAGER_H__
#define __ZONE_MANAGER_H__

#include <map>
#include <utility>
#include <vector>

#include "../../../common/map/zone_type.h"

#include "zone.h"


class ZoneManager {
private:
    std::map<ZoneType, Zone> zones;

public:
    explicit ZoneManager(std::map<ZoneType, Zone>&& zones);

    const Zone& get_zone(const ZoneType& type) const;

    std::vector<const Zone*> get_zones() const;
};

#endif  // __ZONE_MANAGER_H__
