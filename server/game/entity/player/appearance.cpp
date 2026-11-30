#include "appearance.h"

#include "common/protocol/lobby/appearance_ids.h"
#include "common/protocol/lobby/color.h"

Appearance::Appearance(AccessoryID accessory, HatID hat, HairID hair, Color hair_color,
                       ShirtID shirt, PantsID pants, Color pants_color):
        accessory(accessory),
        hat(hat),
        hair(hair),
        hair_color(hair_color),
        shirt(shirt),
        pants(pants),
        pants_color(pants_color) {}

AccessoryID Appearance::get_accessory() const { return accessory; }

void Appearance::set_new_accessory(AccessoryID new_accessory) { accessory = new_accessory; }

HatID Appearance::get_hat() const { return hat; }

void Appearance::set_new_hat(HatID new_hat) { hat = new_hat; }

HairID Appearance::get_hair() const { return hair; }

void Appearance::set_new_hair(HairID new_hair) { hair = new_hair; }

Color Appearance::get_hair_color() const { return hair_color; }

void Appearance::set_new_hair_color(Color color) { hair_color = color; }

ShirtID Appearance::get_shirt() const { return shirt; }

void Appearance::set_new_shirt(ShirtID new_shirt) { shirt = new_shirt; }


PantsID Appearance::get_pants() const { return pants; }

void Appearance::set_new_pants(PantsID new_pants) { pants = new_pants; }


Color Appearance::get_pants_color() const { return pants_color; }

void Appearance::set_new_pants_color(Color color) { pants_color = color; }
