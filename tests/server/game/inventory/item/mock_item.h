#ifndef __MOCK_ITEM_H__
#define __MOCK_ITEM_H__

#include <memory>

#include <gmock/gmock.h>

#include "../../../../../server/game/inventory/item/item.h"
#include "gmock/gmock.h"


class MockItem: public Item {
public:
    MockItem() {}

    MOCK_METHOD(ItemType, get_type, (), (const, override));
    MOCK_METHOD(ItemInfo, get_info, (), (const, override));
    MOCK_METHOD(Quality, get_quality, (), (const, override));
    MOCK_METHOD(ActionResultGame, use, (Context&), (override));

    std::unique_ptr<Item> clone() const override { return nullptr; }
};


#endif  // __MOCK_ITEM_H__
