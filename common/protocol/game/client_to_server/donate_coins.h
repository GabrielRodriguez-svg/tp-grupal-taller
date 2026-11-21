#ifndef __DONATE_COINS_H__
#define __DONATE_COINS_H__

#include <cstdint>

#include "../game_operations.h"

namespace ClientOp {
struct DonateCoinsDTO {
    ClientOp::GameOperations operation;
    uint32_t amount;

    DonateCoinsDTO(const ClientOp::GameOperations& oper, const uint32_t& amount):
            operation(oper), amount(amount) {}
};
}  // namespace ClientOp

#endif  // __DONATE_COINS_H__
