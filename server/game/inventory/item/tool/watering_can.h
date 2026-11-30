#ifndef __WATERING_CAN_H__
#define __WATERING_CAN_H__

#include <memory>

#include "common/protocol/inventory/tool_type.h"
#include "server/game/inventory/item/tool/tool.h"

class WateringCan: public Tool {
private:
    ItemType item_type = ItemType::TOOL;
    ToolType tool_type = ToolType::WATERING_CAN;

public:
    WateringCan() {}

    ItemInfo get_info() const override;

    Quality get_quality() const override;

    ItemType get_type() const override;

    uint8_t get_tool_type() const override;

    ActionResultGame use(Context& context) override;

    uint16_t energy_cost() const override;

    std::unique_ptr<Item> clone() const override;
};

#endif  // __WATERING_CAN_H__
