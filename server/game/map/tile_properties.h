#ifndef __TILE_PROPERTIES_H__
#define __TILE_PROPERTIES_H__

#include <map>

#include "../../../common/map/tile_type.h"

#include "property.h"

class TileProperties {
private:
    std::map<TileType, Property> properties;

public:
    TileProperties();

    Property get_property(const TileType) const;
};

#endif  // __TILE_PROPERTIES_H__
