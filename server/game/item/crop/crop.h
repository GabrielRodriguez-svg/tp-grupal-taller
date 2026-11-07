#ifndef __CROP_H__
#define __CROP_H__

#include "../item.h"

#include "crop_type.h"

class Crop: public Item {
private:
    CropType crop_type;
    ItemType item_type = ItemType::CROP;

public:
    explicit Crop(CropType crop_type);

    CropType get_crop_type() const;

    ItemType get_type() const override;

    ItemInfo get_info() const override;
};

#endif  // __CROP_H__
