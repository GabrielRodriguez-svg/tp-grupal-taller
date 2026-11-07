#include "appearance.h"

Appearance::Appearance(AccessoryID accessory, HatID hat, HairID hair, ShirtID shirt, PantsID pants):
        accessory(accessory), hat(hat), hair(hair), shirt(shirt), pants(pants) {}

AccessoryID Appearance::get_accessory() const { return accessory; }

void Appearance::set_new_accessory(AccessoryID new_accessory) { accessory = new_accessory; }

HatID Appearance::get_hat() const { return hat; }

void Appearance::set_new_hat(HatID new_hat) { hat = new_hat; }

HairID Appearance::get_hair() const { return hair; }

void Appearance::set_new_hair(HairID new_hair) { hair = new_hair; }

ShirtID Appearance::get_shirt() const { return shirt; }

void Appearance::set_new_shirt(ShirtID new_shirt) { shirt = new_shirt; }


PantsID Appearance::get_pants() const { return pants; }

void Appearance::set_new_pants(PantsID new_pants) { pants = new_pants; }
