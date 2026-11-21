#ifndef __APPEARANCE_H__
#define __APPEARANCE_H__

#include "../../../../common/protocol/lobby/appearance_ids.h"
#include "../../../../common/protocol/lobby/color.h"

class Appearance {
private:
    AccessoryID accessory;
    HatID hat;
    HairID hair;
    Color hair_color;
    ShirtID shirt;
    PantsID pants;
    Color pants_color;

public:
    Appearance(AccessoryID accessory, HatID hat, HairID hair, Color hair_color, ShirtID shirt,
               PantsID pants, Color pants_color);

    AccessoryID get_accessory() const;

    void set_new_accessory(AccessoryID accessory);

    HatID get_hat() const;

    void set_new_hat(HatID hat);

    HairID get_hair() const;

    void set_new_hair(HairID hair);

    Color get_hair_color() const;

    void set_new_hair_color(Color color);

    ShirtID get_shirt() const;

    void set_new_shirt(ShirtID shirt);

    PantsID get_pants() const;

    void set_new_pants(PantsID pants);

    Color get_pants_color() const;

    void set_new_pants_color(Color color);
};

#endif  // __APPEARANCE_H__
