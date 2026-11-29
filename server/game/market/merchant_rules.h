#ifndef __MERCHANT_RULES_H__
#define __MERCHANT_RULES_H__

#include "common/entity/npc_type.h"
#include "server/game/entity/npc/catalog_entry.h"

// true si el comerciante le compra ese objeto al jugador
bool merchant_buys(NpcType merchant, const CatalogEntry& entry);

// true si lo vende
bool merchant_sells(NpcType merchant, const CatalogEntry& entry);

#endif  
