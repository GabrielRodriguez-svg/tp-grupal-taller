#ifndef __APPEARANCE_DTO_H__
#define __APPEARANCE_DTO_H__

#include "appearance_ids.h"

struct AppearanceDTO {
    HairID hairstyle;
    AccessoryID accessory;
    HatID hat;
    PantsID pants;
    ShirtID shirt;

    AppearanceDTO(HairID hairstyle, AccessoryID accessory, HatID hat, PantsID pants, ShirtID shirt):
            hairstyle(hairstyle), accessory(accessory), hat(hat), pants(pants), shirt(shirt) {}
};

#endif  // __APPEARANCE_DTO_H__
