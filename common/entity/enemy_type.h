#ifndef __ENEMY_TYPE_H__
#define __ENEMY_TYPE_H__

#include <cstdint>

enum class EnemyType : uint8_t {
    SKELETON = 0x00,
    ORC = 0x01,
    FEMALE_VAMPIRE = 0x02,
    MALE_VAMPIRE = 0x03,
    BLUE_SKULL = 0x04,
    GREEN_SKULL = 0x05
};

#endif  // __ENEMY_TYPE_H__
