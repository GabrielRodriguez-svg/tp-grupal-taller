#ifndef __TOOL_H__
#define __TOOL_H__

#include <cstdint>

#include "../item.h"

class Tool: public Item {
public:
    virtual uint8_t get_tool_type() const = 0;

    virtual uint16_t energy_cost() const = 0;
};

#endif  // __TOOL_H__
