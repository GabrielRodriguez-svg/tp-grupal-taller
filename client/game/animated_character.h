#ifndef CLIENT_GAME_ANIMATED_CHARACTER_H_
#define CLIENT_GAME_ANIMATED_CHARACTER_H_

#include <QPixmap>
#include <chrono>

#include <SDL2pp/SDL2pp.hh>

#include "common/protocol/game/direction.h"
#include "game/character_pose.h"

/*
    Dibuja al jugador en el juego SDL con la animacion de caminata segun su direccion y la pose
    que le corresponde segun su estado.
*/
class AnimatedCharacter {
private:
    using Clock = std::chrono::steady_clock;

    SDL2pp::Texture sheet;
    int row;
    bool flipped;
    bool walking;
    Clock::time_point walking_since;
    CharacterPose pose;

    static SDL2pp::Texture to_texture(SDL2pp::Renderer& renderer, const QPixmap& pixmap);

    int current_step() const;

public:
    AnimatedCharacter(SDL2pp::Renderer& renderer, const QPixmap& sheet_pixmap);

    void set_direction(Direction direction);
    void set_state(EntityState state);
    void draw(SDL2pp::Renderer& renderer, int x, int y, int scale);
    static int top_of(int y, int scale);
};

#endif  // CLIENT_GAME_ANIMATED_CHARACTER_H_
