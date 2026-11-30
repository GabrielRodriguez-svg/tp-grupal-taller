#include "wallet.h"

#include <cstdint>

Wallet::Wallet(uint32_t amount): amount(amount) {}

void Wallet::add_amount(uint32_t more_amount) { amount += more_amount; }

bool Wallet::deduct_amount(uint32_t deduct_amount) {
    if (amount == NO_MONEY) {
        return false;
    }

    if (amount >= deduct_amount) {
        amount -= deduct_amount;
        return true;
    }
    return false;  // sin suficiente plata
}

uint32_t Wallet::get_amount() const { return amount; }
