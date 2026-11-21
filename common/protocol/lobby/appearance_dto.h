#ifndef __APPEARANCE_DTO_H__
#define __APPEARANCE_DTO_H__

#include "appearance_ids.h"
#include "color.h"

struct AppearanceDTO {
    HairID hairstyle;
    Color hair_color;
    AccessoryID accessory;
    HatID hat;
    PantsID pants;
    Color pants_color;
    ShirtID shirt;

    AppearanceDTO(HairID hairstyle, Color hair_color, AccessoryID accessory, HatID hat,
                  PantsID pants, Color pants_color, ShirtID shirt):
            hairstyle(hairstyle),
            hair_color(hair_color),
            accessory(accessory),
            hat(hat),
            pants(pants),
            pants_color(pants_color),
            shirt(shirt) {}
};

#endif  // __APPEARANCE_DTO_H__
