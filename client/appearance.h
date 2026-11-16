#ifndef CLIENT_APPEARANCE_H_
#define CLIENT_APPEARANCE_H_

#include <cstdint>

#include "../common/protocol/appearance_dto.h"

struct Appearance {
    uint8_t hair;
    uint8_t accessory;
    uint8_t hat;
    uint8_t pants;
    uint8_t shirt;
};

inline AppearanceDTO to_dto(const Appearance& appearance) {
    return AppearanceDTO(static_cast<HairID>(appearance.hair),
                         static_cast<AccessoryID>(appearance.accessory),
                         static_cast<HatID>(appearance.hat), static_cast<PantsID>(appearance.pants),
                         static_cast<ShirtID>(appearance.shirt));
}

#endif  // CLIENT_APPEARANCE_H_
