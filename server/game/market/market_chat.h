#ifndef __MARKET_CHAT_H__
#define __MARKET_CHAT_H__

#include <cstdint>
#include <string>

#include "../../../common/entity/npc_type.h"
#include "../entity/player/wallet.h"
#include "../inventory/inventory.h"

#include "market.h"

// interpreta lo que el jugador le escribió a un comerciante, ejecuta la operación
// y devuelve el texto con que el comerciante le responde
std::string run_market_command(const Market& market, NpcType merchant, const std::string& text,
                               Wallet& wallet, Inventory& inventory, uint16_t day = 1);

#endif
