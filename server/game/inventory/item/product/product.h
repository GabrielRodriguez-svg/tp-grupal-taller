#ifndef __PRODUCT_H__
#define __PRODUCT_H__

#include <memory>

#include "../item.h"
#include "common/protocol/inventory/item_type.h"
#include "common/protocol/inventory/product_type.h"

class Product: public Item {
private:
    ItemType item_type = ItemType::ANIMAL_PRODUCT;
    ProductType type;

public:
    explicit Product(const ProductType& type): type(type) {}

    ProductType get_product_type() const;

    ItemType get_type() const override;

    ItemInfo get_info() const override;

    Quality get_quality() const override;

    ActionResultGame use(Context& context) override;

    std::unique_ptr<Item> clone() const override;
};


#endif  // __PRODUCT_H__
