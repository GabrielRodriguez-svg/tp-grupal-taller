#ifndef __WORLD_MAP_CLIENT_H__
#define __WORLD_MAP_CLIENT_H__

#include "../game_operations.h"

namespace ClientOp {
struct WorldMapDTO {
    bool subscribe;

    explicit WorldMapDTO(const bool& subscribe): subscribe(subscribe) {}
};
}  // namespace ClientOp

#endif  // __WORLD_MAP_CLIENT_H__
