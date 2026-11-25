#ifndef __DAY_OK_PROGRESS_H__
#define __DAY_OK_PROGRESS_H__


#include <cstdint>

struct DayOkProgressDTO {
    uint8_t confirmed;
    uint8_t total;

    DayOkProgressDTO(const uint8_t& confirmed, const uint8_t& total):
            confirmed(confirmed), total(total) {}
};

#endif  // __DAY_OK_PROGRESS_H__
