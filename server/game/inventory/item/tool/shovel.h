#ifndef __SHOVEL_H__
#define __SHOVEL_H__

#include <memory>

#include "common/protocol/inventory/tool_type.h"

#include "tool.h"

class Shovel: public Tool {
private:
    ItemType item_type = ItemType::TOOL;
    ToolType tool_type = ToolType::SHOVEL;

public:
    Shovel() {}

    ItemInfo get_info() const override;

    Quality get_quality() const override;

    ItemType get_type() const override;

    uint8_t get_tool_type() const override;

    ActionResultGame use(Context& context) override;

    uint16_t energy_cost() const override;

    std::unique_ptr<Item> clone() const override;
};

#endif  // __SHOVEL_H__
