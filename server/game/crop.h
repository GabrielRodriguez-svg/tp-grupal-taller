#ifndef __CROP_H__
#define __CROP_H__

#include "../../common/crop_type.h"


struct Crop {
    int water_per_day;    // riegos necesarios por día
    int days_to_harvest;  // días de crecimiento hasta poder cosechar
    int base_price;       // precio base, antes del multiplicador de calidad
};

// creo que esto despues va en el .toml
constexpr Crop crop_data(CropType type) {
    switch (type) {
        case CropType::Strawberry:
            return Crop{2, 4, 25};
        case CropType::Onion:
            return Crop{3, 2, 12};
        case CropType::Potato:
            return Crop{2, 3, 18};
        case CropType::Pumpkin:
            return Crop{1, 7, 50};
    }
    return Crop{0, 0, 0};  // caso invalido
}

#endif 
