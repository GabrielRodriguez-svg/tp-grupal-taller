#ifndef __MARKET_H__
#define __MARKET_H__

#include <cstdint>
#include <string>

#include "common/entity/npc_type.h"
#include "common/loader/prices_config.h"
#include "common/loader/quality_config.h"
#include "server/game/entity/player/wallet.h"
#include "server/game/inventory/inventory.h"

class World;

enum class TransactionResult {
    OK,
    UNKNOWN_PRODUCT,
    NOT_OFFERED,
    NOT_ENOUGH_MONEY,
    INVENTORY_FULL,
    NOT_ENOUGH_ITEMS,
    FARM_FULL,
};

class Market {
private:
    PricesConfig prices;
    QualityConfig qualities;
    bool money_set_reward_pending = false;
    bool money_set_reward_active = false;

public:
    Market(PricesConfig prices, QualityConfig qualities);

    TransactionResult buy(NpcType merchant, const std::string& product, uint32_t amount,
                          Wallet& wallet, Inventory& inventory, uint16_t day = 1) const;

    TransactionResult sell(NpcType merchant, const std::string& product, uint32_t amount,
                           Wallet& wallet, Inventory& inventory) const;

    std::string catalog(NpcType merchant, uint16_t day = 1) const;

    void schedule_money_set_reward();
    void start_new_day();
    void restore_money_set_reward(bool active);
    bool has_money_set_reward() const;

    TransactionResult buy_animal(NpcType merchant, const std::string& product, uint32_t amount,
                                 Wallet& wallet, World& world) const;
};

#endif
