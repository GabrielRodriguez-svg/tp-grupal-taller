#ifndef CLIENT_APPEARANCE_H_
#define CLIENT_APPEARANCE_H_

#include <QColor>
#include <cstdint>

#include "common/protocol/appearance_dto.h"

struct Appearance {
    uint8_t hair, accessory, hat, pants, shirt;
    QColor hair_color, pants_color;
};

inline AppearanceDTO to_dto(const Appearance& appearance) {
    // TODO (server): colores
    return AppearanceDTO(static_cast<HairID>(appearance.hair),
                         static_cast<AccessoryID>(appearance.accessory),
                         static_cast<HatID>(appearance.hat), static_cast<PantsID>(appearance.pants),
                         static_cast<ShirtID>(appearance.shirt));
}

#endif  // CLIENT_APPEARANCE_H_
