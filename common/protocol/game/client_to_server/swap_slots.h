#ifndef __SWAP_SLOTS_H__
#define __SWAP_SLOTS_H__

#include "../game_operations.h"


struct SwapSlotsDTO {
    ClientOp::SlotIDX sloat_a;
    ClientOp::SlotIDX sloat_b;

    SwapSlotsDTO(const ClientOp::SlotIDX& slot_a, const ClientOp::SlotIDX& slot_b):
            sloat_a(slot_a), sloat_b(slot_b) {}
};

#endif  // __SWAP_SLOTS_H__
