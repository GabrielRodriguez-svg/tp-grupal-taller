#ifndef __ENTITY_FLAGS_G__
#define __ENTITY_FLAGS_G__

#include <cstdint>

enum class EntityFlags : uint8_t {
    ENTITY_FLAG_NONE = 0,
    ENTITY_FLAG_HAS_PRODUCT = 1u << 0,
    ENTITY_FLAG_FRENZY = 1u << 1,
    ENTITY_FLAG_BLOODED = 1u << 2
};

#endif  // __ENTITY_FLAGS_H__
