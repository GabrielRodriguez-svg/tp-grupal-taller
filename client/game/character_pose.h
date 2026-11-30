#ifndef CLIENT_GAME_CHARACTER_POSE_H_
#define CLIENT_GAME_CHARACTER_POSE_H_

#include <cstdint>

#include "common/entity/entity_state.h"

/*
    Cómo se ve el personaje según su estado.
*/
struct CharacterPose {
    double angle;
    uint8_t red;
    uint8_t green;
    uint8_t blue;

    static CharacterPose of(EntityState state);
};

#endif  // CLIENT_GAME_CHARACTER_POSE_H_
