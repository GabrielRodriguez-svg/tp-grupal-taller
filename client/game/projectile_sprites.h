#ifndef CLIENT_GAME_PROJECTILE_SPRITES_H_
#define CLIENT_GAME_PROJECTILE_SPRITES_H_

#include <cstdint>

#include <SDL2pp/SDL2pp.hh>

#include "common/protocol/game/direction.h"

/*
    Dibuja los proyectiles (llama azul y llama verde). Son una imagen fija que se rota
    según hacia dónde viaja el proyectil.
*/
class ProjectileSprites {
private:
    SDL2pp::Texture blue;
    SDL2pp::Texture green;

    static double angle_for(Direction direction);

public:
    explicit ProjectileSprites(SDL2pp::Renderer& renderer);

    void draw(SDL2pp::Renderer& renderer, uint8_t sub_type, Direction direction, int x, int y);
};

#endif  // CLIENT_GAME_PROJECTILE_SPRITES_H_
