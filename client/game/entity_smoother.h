#ifndef CLIENT_GAME_ENTITY_SMOOTHER_H_
#define CLIENT_GAME_ENTITY_SMOOTHER_H_

#include <cstdint>
#include <unordered_map>

#include "game/game_state.h"
#include "game/smoothed_position.h"

/*
    Mantiene la posición suavizada de cada entidad de la zona. Se actualiza una vez por frame y
    el dibujo la consulta, así todas las entidades se mueven con el mismo criterio.
*/
class EntitySmoother {
private:
    std::unordered_map<EntityID, SmoothedPosition> positions;
    uint32_t last_update_ms;

    void forget_departed(const GameState& state);

public:
    EntitySmoother();

    void update(const GameState& state);
    int x_of(EntityID id) const;
    int y_of(EntityID id) const;
};

#endif  // CLIENT_GAME_ENTITY_SMOOTHER_H_
