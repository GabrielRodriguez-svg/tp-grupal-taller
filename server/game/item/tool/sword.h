#ifndef __SWORD_H__
#define __SWORD_H__

#include "tool.h"
#include "tool_type.h"

class Sword: public Tool {
private:
    ItemType item_type = ItemType::TOOL;
    ToolType tool_type = ToolType::SWORD;

public:
    Sword();

    ItemType get_type() const override;

    ToolType get_tool_type() const override;

    void use() override;
};

#endif  // __SWORD_H__
