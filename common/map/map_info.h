#ifndef __MAP_INFO_H__
#define __MAP_INFO_H__

#include <cstdint>
#include <string>

using MapID = uint16_t;

struct MapInfo {
    MapID id;
    std::string name;
};

#endif  // __MAP_INFO_H__
