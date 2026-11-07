#ifndef __ITEM_H__
#define __ITEM_H__

#include "item_info.h"
#include "item_type.h"

class Item {
public:
    virtual ItemType get_type() const;

    virtual ItemInfo get_info() const;

    virtual void use() {}

    virtual ~Item();
};

#endif  // __ITEM_H__
