#ifndef __WELCOME_H__
#define __WELCOME_H__

#include "../game_operations.h"

struct WelcomeDTO {
    EntityID entity;

    explicit WelcomeDTO(const EntityID& entity): entity(entity) {}
};

#endif  // __WELCOME_H__
