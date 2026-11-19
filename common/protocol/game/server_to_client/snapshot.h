#ifndef __SNAPSHOT_H__
#define __SNAPSHOT_H__

#include <cstdint>
#include <vector>

#include "entity_added.h"

struct SnapshotDTO {
    std::vector<EntityAddedDTO> entities;
};

#endif  // __SNAPSHOT_H__
