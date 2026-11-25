#ifndef __DONATE_ITEM_H__
#define __DONATE_ITEM_H__

#include <cstdint>

#include "../game_operations.h"

struct DonateItemDTO {
    ClientOp::SlotIDX slot;
    uint8_t amount;

    DonateItemDTO(const ClientOp::SlotIDX& slot, const uint8_t amount):
            slot(slot), amount(amount) {}
};

#endif  // __DONATE_ITEM_H__
