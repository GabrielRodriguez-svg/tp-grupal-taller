#ifndef __SNAPSHOT_H__
#define __SNAPSHOT_H__

#include <utility>
#include <vector>

#include "common/entity/entity_info.h"

struct SnapshotDTO {
    std::vector<BaseEntityInfo> entities;

    explicit SnapshotDTO(std::vector<BaseEntityInfo>&& entities): entities(std::move(entities)) {}
};

#endif  // __SNAPSHOT_H__
