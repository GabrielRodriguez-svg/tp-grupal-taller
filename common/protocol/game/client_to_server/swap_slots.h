#ifndef __SWAP_SLOTS_H__
#define __SWAP_SLOTS_H__

#include <cstdint>

#include "../game_operations.h"


namespace ClientOp {
struct SwapSlotsDTO {
    ClientOp::GameOperations operation;
    ClientOp::SlotIDX sloat_a;
    SlotIDX sloat_b;

    SwapSlotsDTO(const ClientOp::GameOperations& oper, const ClientOp::SlotIDX& slot_a,
                 const ClientOp::SlotIDX& slot_b):
            operation(oper), sloat_a(slot_a), sloat_b(slot_b) {}
};
}  // namespace ClientOp

#endif  // __SWAP_SLOTS_H__
