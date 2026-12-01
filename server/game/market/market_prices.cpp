#include "market_prices.h"

#include "common/protocol/inventory/item_type.h"

#include "price_calculator.h"

std::optional<uint16_t> unit_buy_price(const CatalogEntry& entry, const PricesConfig& prices) {
    switch (entry.type) {
        case ItemType::SEED:
            return prices.get_price_of_seed(static_cast<SeedType>(entry.subtype)).price;
        case ItemType::DECORATION:
            return prices.get_price_of_decoration(static_cast<ItemDecorationType>(entry.subtype))
                    .price;
        case ItemType::CHEST:
            return prices.get_price_of_chest().price;
        default:
            return std::nullopt;
    }
}

std::optional<uint16_t> unit_sell_price(const CatalogEntry& entry, Quality quality,
                                        const PricesConfig& prices,
                                        const QualityConfig& qualities) {
    switch (entry.type) {
        case ItemType::CROP: {
            auto base = prices.get_price_of_crop(static_cast<CropType>(entry.subtype)).price;
            return sale_price(base, quality, qualities);
        }
        case ItemType::ORE:
            return prices.get_price_of_ore(static_cast<OreType>(entry.subtype)).price;
        case ItemType::ANIMAL_PRODUCT:
            return prices.get_price_of_product(static_cast<ProductType>(entry.subtype)).price;
        default:
            return std::nullopt;
    }
}
