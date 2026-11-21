#ifndef __QUALITY_H__
#define __QUALITY_H__

#include <cstdint>


enum class Quality : uint8_t {
    Base = 0x00,
    Good = 0x01,
    Excellent = 0x02,
    Incredible = 0x03,
    Perfect = 0x04
};


constexpr double quality_multiplier(Quality quality) {
    switch (quality) {
        case Quality::Base:
            return 1.0;
        case Quality::Good:
            return 1.25;
        case Quality::Excellent:
            return 2.0;
        case Quality::Incredible:
            return 4.0;
        case Quality::Perfect:
            return 8.0;
    }
    return 1.0;
}

static_assert(quality_multiplier(Quality::Base) == 1.0);
static_assert(quality_multiplier(Quality::Good) == 1.25);
static_assert(quality_multiplier(Quality::Excellent) == 2.0);
static_assert(quality_multiplier(Quality::Incredible) == 4.0);
static_assert(quality_multiplier(Quality::Perfect) == 8.0);

#endif
