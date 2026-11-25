#ifndef __GAME_SETS_H__
#define __GAME_SETS_H__

#include <cstdint>

enum class SetType : uint8_t {
    CROP_SET = 0x01,
    METALS_SET = 0x02,
    ANIMAL_SET = 0x03,
    FIGHT_SET = 0x04,
    MONEY_SET = 0x05
};

#endif  // __GAME_SETS_H__
