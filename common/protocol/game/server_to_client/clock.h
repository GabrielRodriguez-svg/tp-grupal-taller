#ifndef __CLOCK_H__
#define __CLOCK_H__

#include <cstdint>

struct ClockDTO {
    uint16_t day;
    uint16_t minutes;

    ClockDTO(const uint16_t& day, const uint16_t& minutes): day(day), minutes(minutes) {}
};

#endif  // __CLOCK_H__
