#ifndef __WALLET_H__
#define __WALLET_H__

#include <cstdint>

static constexpr uint32_t NO_MONEY = 0;


class Wallet {
private:
    uint32_t amount;

public:
    explicit Wallet(uint32_t amount);

    void add_amount(uint16_t more_amount);

    bool deduct_amount(uint16_t deduct_amount);

    uint32_t get_amount() const;
};

#endif  // __WALLET_H__
