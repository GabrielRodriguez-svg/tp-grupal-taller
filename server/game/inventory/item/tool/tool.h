#ifndef __TOOL_H__
#define __TOOL_H__

#include "../../../../../common/protocol/inventory/tool_type.h"
#include "../item.h"

class Tool: public Item {
public:
    virtual ItemType get_type() const override;

    virtual ToolType get_tool_type() const;

    virtual bool use(Context& context) override;
};

#endif  // __TOOL_H__
