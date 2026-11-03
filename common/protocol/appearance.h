#ifndef __APPEARANCE_H__
#define __APPEARANCE_H__

#include "appearance_ids.h"

struct AppearanceDTO {
    HairID hairstyle;
    AccessoryID accesory;
    HatID hat;
    PantsID pants;
    ShirtID shirt;

    AppearanceDTO(HairID hairstyle, AccessoryID accessory, HatID hat, PantsID pants, ShirtID shirt):
            hairstyle(hairstyle), accesory(accessory), hat(hat), pants(pants), shirt(shirt) {}
};

#endif  // __OUTFIT_H__
