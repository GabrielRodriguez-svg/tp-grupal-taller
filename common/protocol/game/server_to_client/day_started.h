#ifndef __DAY_STARTED_H__
#define __DAY_STARTED_H__

#include <cstdint>

struct DayStartedDTO {
    uint16_t day;

    explicit DayStartedDTO(const uint16_t& day): day(day) {}
};

#endif  // __DAY_STARTED_H__
