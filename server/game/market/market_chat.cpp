#include "market_chat.h"

#include "market_command.h"

namespace {

std::string answer_to_buy(TransactionResult result, const MarketCommand& command, uint32_t paid) {
    switch (result) {
        case TransactionResult::OK:
            return "Compraste " + std::to_string(command.amount) + " " + command.product + " por " +
                   std::to_string(paid) + ".";
        case TransactionResult::NOT_ENOUGH_MONEY:
            return "No te alcanza para comprar este producto.";
        case TransactionResult::UNKNOWN_PRODUCT:
            return "No conozco ese producto.";
        case TransactionResult::NOT_OFFERED:
            return "No vendo ese producto.";
        case TransactionResult::INVENTORY_FULL:
            return "No tenés lugar en el inventario.";
        case TransactionResult::FARM_FULL:
            return "No hay espacio disponible o se alcanzó el límite de animales.";
        case TransactionResult::NOT_ENOUGH_ITEMS:
            break;  // solo puede pasar al vender
    }
    return "";
}

std::string answer_to_sell(TransactionResult result, const MarketCommand& command,
                           uint32_t earned) {
    switch (result) {
        case TransactionResult::OK:
            return "Vendiste " + std::to_string(command.amount) + " " + command.product + " por " +
                   std::to_string(earned) + ".";
        case TransactionResult::NOT_ENOUGH_ITEMS:
            return "No tenés tantos para vender.";
        case TransactionResult::UNKNOWN_PRODUCT:
            return "No conozco ese producto.";
        case TransactionResult::NOT_OFFERED:
            return "No compro ese producto.";
        case TransactionResult::NOT_ENOUGH_MONEY:
        case TransactionResult::INVENTORY_FULL:
        case TransactionResult::FARM_FULL:
            break;  // solo puede pasa al comprar
    }
    return "";
}

}  // namespace


std::string run_market_command(const Market& market, NpcType merchant, const std::string& text,
                               Wallet& wallet, Inventory& inventory, uint16_t day) {
    auto command = parse_market_command(text);
    uint32_t money_before = wallet.get_amount();

    if (command.kind == MarketCommandKind::BUY) {
        auto result = market.buy(merchant, command.product, command.amount, wallet, inventory, day);
        uint32_t paid = money_before - wallet.get_amount();
        return answer_to_buy(result, command, paid);
    }

    if (command.kind == MarketCommandKind::SELL) {
        auto result = market.sell(merchant, command.product, command.amount, wallet, inventory);
        uint32_t earned = wallet.get_amount() - money_before;
        return answer_to_sell(result, command, earned);
    }

    if (command.kind == MarketCommandKind::INVALID) {
        return "No entendí lo que pediste.";
    }

    if (command.kind == MarketCommandKind::CONSULT_CATALOG) {
        return market.catalog(merchant, day);
    }

    return "";
}
