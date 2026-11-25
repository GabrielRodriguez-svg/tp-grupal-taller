#ifndef __DAY_ENDED_H__
#define __DAY_ENDED_H__

#include <cstdint>

enum class DayEndedReason : uint8_t {
    CLOCK_ENDED = 0x00,
    PLAYERS_UNCONSCIOUS = 0x01,
};


struct DayEndedDTO {
    DayEndedReason reason;

    explicit DayEndedDTO(const DayEndedReason& reason): reason(reason) {}
};


#endif  // __DAY_ENDED_H__
