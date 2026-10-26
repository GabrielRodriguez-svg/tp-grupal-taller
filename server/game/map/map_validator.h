#ifndef __MAP_VALIDATOR_H__
#define __MAP_VALIDATOR_H__

#include <map>

#include "zone.h"
#include "zone_type.h"

class MapValidator {
private:
public:
    MapValidator() = default;

    bool is_valid(const std::map<ZoneType, Zone>& zones) const;

    ~MapValidator() = default;
};

#endif  // __MAP_VALIDATOR_H__
