#ifndef __ITEM_H__
#define __ITEM_H__

#include <memory>

#include "../../../../common/protocol/inventory/item_info.h"
#include "../../../../common/protocol/inventory/item_type.h"
#include "../../../../common/protocol/inventory/quality.h"
#include "../../context.h"
#include "server/game/action_result_game.h"

class Item {
public:
    virtual ItemType get_type() const = 0;

    virtual ItemInfo get_info() const = 0;

    virtual Quality get_quality() const = 0;

    virtual ActionResultGame use(Context& context) = 0;

    bool operator==(const Item& other) const {
        const auto info_a = get_info();
        const auto info_b = other.get_info();

        return info_a.item_type == info_b.item_type && info_a.subtype == info_b.subtype &&
               info_a.quality == info_b.quality;
    }

    virtual std::unique_ptr<Item> clone() const = 0;

    virtual ~Item() = default;
};

#endif  // __ITEM_H__
