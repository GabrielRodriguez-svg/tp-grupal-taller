#ifndef __APPEARANCE_H__
#define __APPEARANCE_H__

#include "../../../../common/protocol/lobby/appearance_ids.h"

class Appearance {
private:
    AccessoryID accessory;
    HatID hat;
    HairID hair;
    ShirtID shirt;
    PantsID pants;

public:
    Appearance(AccessoryID accessory, HatID hat, HairID hair, ShirtID shirt, PantsID pants);

    AccessoryID get_accessory() const;

    void set_new_accessory(AccessoryID accessory);

    HatID get_hat() const;

    void set_new_hat(HatID hat);

    HairID get_hair() const;

    void set_new_hair(HairID hair);

    ShirtID get_shirt() const;

    void set_new_shirt(ShirtID shirt);

    PantsID get_pants() const;

    void set_new_pants(PantsID pants);
};

#endif  // __APPEARANCE_H__
