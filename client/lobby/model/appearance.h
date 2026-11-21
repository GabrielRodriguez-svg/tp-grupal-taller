#ifndef CLIENT_APPEARANCE_H_
#define CLIENT_APPEARANCE_H_

#include <QColor>
#include <cstdint>

#include "common/protocol/lobby/appearance_dto.h"

struct Appearance {
    uint8_t hair, accessory, hat, pants, shirt;
    QColor hair_color, pants_color;
};

inline Color to_color(const QColor& color) {
    return Color{static_cast<uint8_t>(color.red()), static_cast<uint8_t>(color.green()),
                 static_cast<uint8_t>(color.blue())};
}

inline AppearanceDTO to_dto(const Appearance& appearance) {
    return AppearanceDTO(static_cast<HairID>(appearance.hair), to_color(appearance.hair_color),
                         static_cast<AccessoryID>(appearance.accessory),
                         static_cast<HatID>(appearance.hat), static_cast<PantsID>(appearance.pants),
                         to_color(appearance.pants_color), static_cast<ShirtID>(appearance.shirt));
}

#endif  // CLIENT_APPEARANCE_H_
