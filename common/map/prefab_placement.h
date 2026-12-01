#ifndef __PREFAB_PLACEMENT_H__
#define __PREFAB_PLACEMENT_H__

#include <cstdint>
#include <string>

struct PrefabPlacement {
    uint8_t layer;
    std::string prefab_id;
    std::string tileset_id;
    uint16_t x;
    uint16_t y;
};

#endif  // __PREFAB_PLACEMENT_H__
