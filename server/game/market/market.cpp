#include "market.h"

#include <algorithm>
#include <memory>
#include <utility>
#include <vector>

#include "../inventory/item/seed/seed.h"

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

void add_to_list(std::string& list, const std::string& name, uint16_t price) {
    if (!list.empty()) {
        list += ", ";
    }
    list += name + " " + std::to_string(price);
}

}  // namespace


Market::Market(PricesConfig prices, QualityConfig qualities):
        prices(std::move(prices)), qualities(qualities) {}

TransactionResult Market::buy(NpcType merchant, const std::string& product, uint32_t amount,
                              Wallet& wallet, Inventory& inventory) const {
    auto entry = product_to_buy(product);
    if (!entry.has_value()) {
        return TransactionResult::UNKNOWN_PRODUCT;
    }
    if (!merchant_sells(merchant, entry.value())) {
        return TransactionResult::NOT_OFFERED;
    }
    auto unit_price = unit_buy_price(entry.value(), prices);
    if (!unit_price.has_value()) {
        return TransactionResult::NOT_OFFERED;
    }
    if (entry->type != ItemType::SEED) {
        // falta: decoraciones y cofres cuando existan sus ítems en el inventario
        return TransactionResult::NOT_OFFERED;
    }

    uint64_t total = static_cast<uint64_t>(unit_price.value()) * amount;
    if (wallet.get_amount() < total) {
        return TransactionResult::NOT_ENOUGH_MONEY;
    }

    auto item = std::make_unique<Seed>(static_cast<SeedType>(entry->subtype));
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
        auto unit_price = unit_sell_price(entry, quality, prices, qualities).value();

        inventory.reduce_amount_of_item(static_cast<uint8_t>(slot), taken);
        earned += static_cast<uint64_t>(unit_price) * taken;
        remaining -= taken;
        if (remaining == 0) {
            break;
        }
    }

    wallet.add_amount(static_cast<uint32_t>(earned));
    return TransactionResult::OK;
}

std::string Market::catalog(NpcType merchant) const {
    std::string sells;
    for (const auto& name: buyable_product_names()) {
        auto entry = product_to_buy(name).value();

        // por ahora solo se pueden comprar semillas (Market::buy)
        if (entry.type != ItemType::SEED || !merchant_sells(merchant, entry)) {
            continue;
        }
        add_to_list(sells, name, unit_buy_price(entry, prices).value());
    }

    std::string buys;
    for (const auto& name: sellable_product_names()) {
        auto entry = product_to_sell(name).value();

        // por ahora solo se pueden vender cultivos (Market::sell)
        if (entry.type != ItemType::CROP || !merchant_buys(merchant, entry)) {
            continue;
        }
        add_to_list(buys, name, unit_sell_price(entry, Quality::Base, prices, qualities).value());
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
