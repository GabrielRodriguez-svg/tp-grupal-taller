#include "market.h"

#include <algorithm>
#include <cstddef>
#include <memory>
#include <stdexcept>
#include <utility>
#include <vector>

#include "../inventory/item/seed/seed.h"
#include "../world.h"
#include "common/entity/animal_type.h"
#include "server/game/inventory/item/chest_item.h"
#include "server/game/inventory/item/decoration/decoration.h"

#include "market_prices.h"
#include "merchant_rules.h"
#include "product_names.h"

namespace {

std::string merchant_display_name(NpcType merchant) {
    switch (merchant) {
        case NpcType::PIERRE:
            return "Pierre";
        case NpcType::CLINT:
            return "Clint";
        case NpcType::MARNIE:
            return "Marnie";
        case NpcType::ROBIN:
            return "Robin";
    }
    return "";
}

void add_to_list(std::string& list, const std::string& name, uint32_t price) {
    if (!list.empty()) {
        list += ", ";
    }
    list += name + " " + std::to_string(price);
}

}  // namespace

namespace {

std::vector<std::string> robin_daily_products(uint16_t day) {
    std::vector<std::string> products;
    for (const auto& name: buyable_product_names()) {
        const auto entry = product_to_buy(name);
        if (entry && merchant_sells(NpcType::ROBIN, *entry)) {
            products.push_back(name);
        }
    }
    if (products.empty()) {
        return products;
    }

    const auto day_index = day == 0 ? 0u : static_cast<unsigned>(day - 1);
    const auto first = (day_index * 7u) % products.size();
    std::vector<std::string> daily;
    for (std::size_t i = 0; i < std::min<std::size_t>(7, products.size()); ++i) {
        daily.push_back(products[(first + i) % products.size()]);
    }
    return daily;
}

bool is_robin_daily_product(const std::string& name, uint16_t day) {
    const auto daily = robin_daily_products(day);
    return std::find(daily.begin(), daily.end(), name) != daily.end();
}

}  // namespace


Market::Market(PricesConfig prices, QualityConfig qualities):
        prices(std::move(prices)), qualities(qualities) {}

TransactionResult Market::buy(NpcType merchant, const std::string& product, uint32_t amount,
                              Wallet& wallet, Inventory& inventory, uint16_t day) const {
    auto entry = product_to_buy(product);
    if (!entry.has_value()) {
        return TransactionResult::UNKNOWN_PRODUCT;
    }
    if (!merchant_sells(merchant, entry.value())) {
        return TransactionResult::NOT_OFFERED;
    }
    if (merchant == NpcType::ROBIN && !is_robin_daily_product(product, day)) {
        return TransactionResult::NOT_OFFERED;
    }
    const auto base_price = unit_buy_price(entry.value(), prices);
    if (!base_price.has_value()) {
        return TransactionResult::NOT_OFFERED;
    }
    std::unique_ptr<Item> item;
    if (entry->type == ItemType::SEED) {
        item = std::make_unique<Seed>(static_cast<SeedType>(entry->subtype));
    } else if (entry->type == ItemType::DECORATION) {
        item = std::make_unique<Decoration>(static_cast<ItemDecorationType>(entry->subtype));
    } else if (entry->type == ItemType::CHEST) {
        item = std::make_unique<ChestItem>();
    } else {
        return TransactionResult::NOT_OFFERED;
    }

    const uint32_t unit_price =
            money_set_reward_active ? base_price.value() / 2u : base_price.value();
    const uint64_t total = static_cast<uint64_t>(unit_price) * amount;
    if (wallet.get_amount() < total) {
        return TransactionResult::NOT_ENOUGH_MONEY;
    }

    if (inventory.add_item(std::move(item), amount) != InventoryResponse::OK) {
        return TransactionResult::INVENTORY_FULL;
    }

    wallet.deduct_amount(static_cast<uint32_t>(total));

    return TransactionResult::OK;
}


TransactionResult Market::sell(NpcType merchant, const std::string& product, uint32_t amount,
                               Wallet& wallet, Inventory& inventory) const {

    auto maybe_entry = product_to_sell(product);
    if (!maybe_entry.has_value()) {
        return TransactionResult::UNKNOWN_PRODUCT;
    }
    const CatalogEntry& entry = maybe_entry.value();
    if (!merchant_buys(merchant, entry)) {
        return TransactionResult::NOT_OFFERED;
    }
    auto items = inventory.list_items();

    // slots que tienen este producto y cuantos hay en total
    std::vector<size_t> slots;
    uint64_t owned = 0;
    for (size_t slot = 0; slot < items.size(); ++slot) {
        const auto& info = items[slot].info;
        if (info.item_type == static_cast<uint8_t>(entry.type) && info.subtype == entry.subtype) {
            slots.push_back(slot);
            owned += items[slot].amount;
        }
    }
    if (owned < amount) {
        return TransactionResult::NOT_ENOUGH_ITEMS;
    }

    // primero vende las de menor calidad para conservar las mejores
    std::stable_sort(slots.begin(), slots.end(), [&items](size_t a, size_t b) {
        return items[a].info.quality < items[b].info.quality;
    });

    uint64_t earned = 0;
    uint32_t remaining = amount;
    for (size_t slot: slots) {
        uint32_t taken = std::min<uint32_t>(remaining, items[slot].amount);
        auto quality = static_cast<Quality>(items[slot].info.quality);
        const uint32_t unit_price = unit_sell_price(entry, quality, prices, qualities).value();

        inventory.reduce_amount_of_item(static_cast<uint8_t>(slot), taken);
        earned += static_cast<uint64_t>(unit_price) * (money_set_reward_active ? 2u : 1u) * taken;
        remaining -= taken;
        if (remaining == 0) {
            break;
        }
    }

    wallet.add_amount(static_cast<uint32_t>(earned));
    return TransactionResult::OK;
}

std::string Market::catalog(NpcType merchant, uint16_t day) const {
    std::string sells;
    for (const auto& name: buyable_product_names()) {
        auto entry = product_to_buy(name).value();

        if (!merchant_sells(merchant, entry) ||
            (merchant == NpcType::ROBIN && !is_robin_daily_product(name, day))) {
            continue;
        }
        const auto price = unit_buy_price(entry, prices).value();
        add_to_list(sells, name, money_set_reward_active ? price / 2u : price);
    }

    std::string buys;
    for (const auto& name: sellable_product_names()) {
        auto entry = product_to_sell(name).value();

        // por ahora solo se pueden vender cultivos (Market::sell)
        if (entry.type != ItemType::CROP || !merchant_buys(merchant, entry)) {
            continue;
        }
        const auto price = unit_sell_price(entry, Quality::Base, prices, qualities).value();
        add_to_list(buys, name, price * (money_set_reward_active ? 2u : 1u));
    }

    auto who = merchant_display_name(merchant);
    std::string text;

    if (!sells.empty()) {
        text += who + " vende: " + sells + ".";
    }

    if (!buys.empty()) {
        text += (text.empty() ? "" : " ") + who + " compra: " + buys + ".";
    }

    if (text.empty()) {
        return who + " no tiene nada para ofrecerte.";
    }
    return text;
}

void Market::schedule_money_set_reward() { money_set_reward_pending = true; }

void Market::start_new_day() {
    money_set_reward_active = money_set_reward_pending;
    money_set_reward_pending = false;
}

void Market::restore_money_set_reward(bool active) {
    money_set_reward_active = active;
    money_set_reward_pending = false;
}

bool Market::has_money_set_reward() const { return money_set_reward_active; }

TransactionResult Market::buy_animal(NpcType merchant, const std::string& product, uint32_t amount,
                                     Wallet& wallet, World& world) const {
    if (merchant != NpcType::MARNIE) {
        return TransactionResult::NOT_OFFERED;
    }
    if (amount == 0) {
        return TransactionResult::FARM_FULL;
    }

    AnimalType type;
    if (product == "cow" || product == "cows" || product == "vaca" || product == "vacas") {
        type = AnimalType::COW;
    } else if (product == "chicken" || product == "chickens" || product == "gallina" ||
               product == "gallinas") {
        type = AnimalType::CHICKEN;
    } else {
        return TransactionResult::NOT_OFFERED;
    }

    const auto base_price = prices.get_price_of_animal(type).price;
    const uint32_t unit_price = money_set_reward_active ? base_price / 2u : base_price;
    const uint64_t total = static_cast<uint64_t>(unit_price) * amount;
    if (total > wallet.get_amount()) {
        return TransactionResult::NOT_ENOUGH_MONEY;
    }
    if (!world.purchase_animals(type, amount)) {
        return TransactionResult::FARM_FULL;
    }

    if (!wallet.deduct_amount(static_cast<uint32_t>(total))) {
        throw std::logic_error("animal purchase wallet changed during a serialized transaction");
    }
    return TransactionResult::OK;
}
