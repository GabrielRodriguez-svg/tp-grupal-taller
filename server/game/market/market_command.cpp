#include "market_command.h"

#include <cctype>
#include <limits>
#include <optional>
#include <sstream>

namespace {

MarketCommand invalid_command() { return MarketCommand{MarketCommandKind::INVALID, "", 1}; }

// descarta letras y negativos
// si no entra en un uint32_t, devuelve nullopt
std::optional<uint32_t> parse_amount(const std::string& token) {
    uint64_t value = 0;
    for (char c: token) {
        if (!std::isdigit(static_cast<unsigned char>(c))) {
            return std::nullopt;
        }
        value = value * 10 + static_cast<uint64_t>(c - '0');
        if (value > std::numeric_limits<uint32_t>::max()) {
            return std::nullopt;
        }
    }
    if (value == 0) {
        return std::nullopt;
    }
    return static_cast<uint32_t>(value);
}

}  // namespace


MarketCommand parse_market_command(const std::string& text) {
    std::istringstream words(text);
    std::string keyword;
    std::string product;
    std::string amount_token;
    std::string extra;
    words >> keyword >> product >> amount_token >> extra;

    if (keyword == "/consultar_catalogo") {
        return MarketCommand{MarketCommandKind::CONSULT_CATALOG, "", 1};
    }

    if (keyword == "/comprar" || keyword == "/vender") {
        if (product.empty() || !extra.empty()) {
            return invalid_command();
        }

        uint32_t amount = 1;
        if (!amount_token.empty()) {
            auto parsed = parse_amount(amount_token);
            if (!parsed.has_value()) {
                return invalid_command();
            }
            amount = parsed.value();
        }

        auto kind = (keyword == "/comprar") ? MarketCommandKind::BUY : MarketCommandKind::SELL;
        return MarketCommand{kind, product, amount};
    }

    return invalid_command();
}
