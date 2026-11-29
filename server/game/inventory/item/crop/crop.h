#ifndef __CROP_H__
#define __CROP_H__


#include <memory>

#include "../../../../../common/protocol/inventory/crop_type.h"
#include "../../../../../common/protocol/inventory/quality.h"
#include "../item.h"

class Crop: public Item {
private:
    CropType crop_type;
    ItemType item_type = ItemType::CROP;
    Quality quality;

public:
    explicit Crop(CropType crop_type, Quality quality);

    CropType get_crop_type() const;

    ItemType get_type() const override;

    ItemInfo get_info() const override;

    Quality get_quality() const override;

    ActionResultGame use(Context& context) override;

    std::unique_ptr<Item> clone() const override;
};

#endif  // __CROP_H__
