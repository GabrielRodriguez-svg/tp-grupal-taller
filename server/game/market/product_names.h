#ifndef __PRODUCT_NAMES_H__
#define __PRODUCT_NAMES_H__

#include <optional>
#include <string>
#include <vector>

#include "server/game/entity/npc/catalog_entry.h"

std::optional<CatalogEntry> product_to_buy(const std::string& name);

std::optional<CatalogEntry> product_to_sell(const std::string& name);

std::vector<std::string> buyable_product_names();

std::vector<std::string> sellable_product_names();

#endif 
