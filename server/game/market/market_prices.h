#ifndef __MARKET_PRICES_H__
#define __MARKET_PRICES_H__

#include <cstdint>
#include <optional>

#include "common/loader/prices_config.h"
#include "common/loader/quality_config.h"
#include "common/protocol/inventory/quality.h"
#include "server/game/entity/npc/catalog_entry.h"

std::optional<uint16_t> unit_buy_price(const CatalogEntry& entry, const PricesConfig& prices);

std::optional<uint16_t> unit_sell_price(const CatalogEntry& entry, Quality quality,
                                        const PricesConfig& prices, const QualityConfig& qualities);

#endif
