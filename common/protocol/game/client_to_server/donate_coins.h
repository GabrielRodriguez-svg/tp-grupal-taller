#ifndef __DONATE_COINS_H__
#define __DONATE_COINS_H__

#include <cstdint>

struct DonateCoinsDTO {
    uint32_t amount;

    explicit DonateCoinsDTO(const uint32_t& amount): amount(amount) {}
};

#endif  // __DONATE_COINS_H__
