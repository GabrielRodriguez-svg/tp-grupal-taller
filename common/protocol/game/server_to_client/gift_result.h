#ifndef __GIFT_RESULT_H__
#define __GIFT_RESULT_H__

#include <cstdint>

enum class GiftResult : uint8_t { ACCEPTED = 0x00, REFUSED = 0x01, EXPIRED = 0x02 };

struct GiftResultDTO {
    uint16_t gift_id;
    GiftResult result;

    GiftResultDTO(const uint16_t& gift_id, const GiftResult& result):
            gift_id(gift_id), result(result) {}
};

#endif  // __GIFT_RESULT_H__
