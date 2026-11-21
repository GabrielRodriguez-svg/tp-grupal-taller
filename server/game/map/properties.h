#ifndef __PROPERTIES_H__
#define __PROPERTIES_H__

#include <map>

#include "../../../common/map/decoration_type.h"
#include "../../../common/map/tile_type.h"

#include "property.h"

class Properties {
private:
    std::map<TileType, TileProperty> tile_properties;
    std::map<DecorationType, DecorationProperty> decoration_properties;

    void load_tile_properties();

    void load_decoration_properties();

public:
    Properties();

    TileProperty get_tile_property(const TileType& type) const;

    DecorationProperty get_decoration_property(const DecorationType& type) const;
};

#endif  // __PROPERTIES_H__
