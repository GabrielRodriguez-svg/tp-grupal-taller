#ifndef __PICKAXE_H__
#define __PICKAXE_H__

#include <memory>

#include "common/protocol/inventory/tool_type.h"

#include "tool.h"

class Pickaxe: public Tool {
private:
    ItemType item_type = ItemType::TOOL;
    ToolType tool_type = ToolType::PICKAXE;

public:
    Pickaxe() {}

    ItemInfo get_info() const override;

    Quality get_quality() const override;

    ItemType get_type() const override;

    uint8_t get_tool_type() const override;

    ActionResultGame use(Context& context) override;

    uint16_t energy_cost() const override;

    std::unique_ptr<Item> clone() const override;
};

#endif  // __PICKAXE_H__
