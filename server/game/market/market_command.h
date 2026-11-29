#ifndef __MARKET_COMMAND_H__
#define __MARKET_COMMAND_H__

#include <cstdint>
#include <string>

enum class MarketCommandKind { CONSULT_CATALOG, BUY, SELL, INVALID };

struct MarketCommand {
    MarketCommandKind kind;
    std::string product;
    uint32_t amount = 1;
};

MarketCommand parse_market_command(const std::string& text);

#endif 
