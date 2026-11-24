#ifndef __WELCOME_H__
#define __WELCOME_H__

#include "../game_operations.h"

namespace ServerOp {
struct WelcomeDTO {
    EntityID entity;  // el id de la entidad del jugador

    explicit WelcomeDTO(const EntityID& entity): entity(entity) {}
};
}  // namespace ServerOp

#endif  // __WELCOME_H__
