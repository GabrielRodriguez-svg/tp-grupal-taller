#ifndef __ZONE_MANAGER_H__
#define __ZONE_MANAGER_H__

#include <map>
#include <utility>

#include "zone.h"
#include "zone_type.h"


class ZoneManager {
private:
    std::map<ZoneType, Zone> zones;

public:
    explicit ZoneManager(std::map<ZoneType, Zone>&& zones);

    const Zone& get_zone(const ZoneType& type) const;
};

#endif  // __ZONE_MANAGER_H__
