#ifndef __DECORATION_H__
#define __DECORATION_H__

#include <memory>

#include "../item.h"
#include "common/map/decoration_type.h"
#include "common/protocol/inventory/decoration_type.h"

class Decoration: public Item {
private:
    ItemType item_type = ItemType::DECORATION;
    ItemDecorationType deco_type;

public:
    explicit Decoration(const ItemDecorationType& deco_type): deco_type(deco_type) {}

    ItemDecorationType get_deco_type() const;

    ItemType get_type() const override;

    ItemInfo get_info() const override;

    Quality get_quality() const override;

    ActionResultGame use(Context& context) override;

    std::unique_ptr<Item> clone() const override;
};


#endif  // __DECORATION_H__
