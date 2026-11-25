#ifndef __ENTITY_ADDED_H__
#define __ENTITY_ADDED_H__

#include <utility>

#include "common/entity/entity_info.h"

struct EntityAddedDTO {
    AllEntityInfo entity_info;

    explicit EntityAddedDTO(AllEntityInfo&& entity_info): entity_info(std::move(entity_info)) {}
};

#endif  // __ENTITY_ADDED_H__
