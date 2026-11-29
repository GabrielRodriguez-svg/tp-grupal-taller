#ifndef __MARKET_H__
#define __MARKET_H__

#include <cstdint>
#include <string>

#include "common/entity/npc_type.h"
#include "common/loader/prices_config.h"
#include "common/loader/quality_config.h"
#include "server/game/entity/player/wallet.h"
#include "server/game/inventory/inventory.h"

enum class TransactionResult {
    OK,
    UNKNOWN_PRODUCT,
    NOT_OFFERED,
    NOT_ENOUGH_MONEY,
    INVENTORY_FULL,
    NOT_ENOUGH_ITEMS,
};

class Market {
private:
    PricesConfig prices;
    QualityConfig qualities;

public:
    Market(PricesConfig prices, QualityConfig qualities);

    TransactionResult buy(NpcType merchant, const std::string& product, uint32_t amount,
                          Wallet& wallet, Inventory& inventory) const;

    TransactionResult sell(NpcType merchant, const std::string& product, uint32_t amount,
                           Wallet& wallet, Inventory& inventory) const;

    std::string catalog(NpcType merchant) const;

};

#endif
