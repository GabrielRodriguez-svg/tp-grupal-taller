#ifndef __ZONE_VALIDATOR_H__
#define __ZONE_VALIDATOR_H__

#include "zone.h"

class ZoneValidator {
private:
    bool is_valid_house(const Zone& zone) const;

    bool is_valid_farm(const Zone& zone) const;

    bool is_valid_dungeon(const Zone& zone) const;

    bool is_valid_village(const Zone& zone) const;

public:
    ZoneValidator() = default;

    bool is_valid(const Zone& zone) const;

    ~ZoneValidator() = default;
};

#endif  // __ZONE_VALIDATOR_H__
