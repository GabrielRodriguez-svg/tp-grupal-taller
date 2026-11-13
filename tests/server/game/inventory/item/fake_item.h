#ifndef __FAKE_ITEM_H__
#define __FAKE_ITEM_H__

#include <cstdint>
#include <memory>

#include <gmock/gmock.h>

#include "../../../../../server/game/inventory/item/item.h"

namespace ItemTest {
class FakeItem: public Item {
private:
    ItemType type_;
    uint8_t subtype_;
    Quality quality_;

public:
    FakeItem(ItemType type, uint8_t subtype, Quality quality = Quality::Base):
            type_(type), subtype_(subtype), quality_(quality) {}

    ItemType get_type() const override { return type_; }
    Quality get_quality() const override { return quality_; }
    ItemInfo get_info() const override {
        return ItemInfo{.item_type = static_cast<uint8_t>(type_),
                        .subtype = subtype_,
                        .quality = static_cast<uint8_t>(quality_)};
    }
    bool use(Context&) override { return false; }
    std::unique_ptr<Item> clone() const override { return std::make_unique<FakeItem>(*this); }
};
}  // namespace ItemTest

#endif  // __FAKE_ITEM_H__
