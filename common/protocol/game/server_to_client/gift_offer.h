#ifndef __GIFT_OFFER_H__
#define __GIFT_OFFER_H__

#include <cstdint>
#include <string>

#include "common/protocol/inventory/item_info.h"

struct GiftOfferDTO {
    uint16_t gift_id;
    std::string from;  // quien lo manda
    SlotInfo item;

    GiftOfferDTO(const uint16_t& gift_id, const std::string& from, const SlotInfo& item):
            gift_id(gift_id), from(from), item(item) {}
};

#endif  // __GIFT_OFFER_H__
