#ifndef __CROP_DATA_H__
#define __CROP_DATA_H__

#include "../../../common/protocol/inventory/crop_type.h"


struct CropData {
    int water_per_day;    // riegos necesarios por día
    int days_to_harvest;  // días de crecimiento hasta poder cosechar
    int base_price;       // precio base, antes del multiplicador de calidad
};

// creo que esto despues va en el .toml
constexpr CropData crop_data(CropType type) {
    switch (type) {
        case CropType::STRAWBERRY:
            return CropData{2, 4, 25};
        case CropType::GREEN_ONION:
            return CropData{3, 2, 12};
        case CropType::POTATO:
            return CropData{2, 3, 18};
        case CropType::PUMPKIN:
            return CropData{1, 7, 50};
    }
    return CropData{0, 0, 0};  // caso invalido
}

#endif  // __CROP_DATA_H__
