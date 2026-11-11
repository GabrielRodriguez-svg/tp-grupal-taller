#ifndef __TOOL_H__
#define __TOOL_H__

#include "../item.h"

#include "tool_type.h"

class Tool: public Item {
public:
    virtual ItemType get_type() const override;

    virtual ToolType get_tool_type() const;

    virtual void use() override;
};

#endif  // __TOOL_H__
