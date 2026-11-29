#ifndef CLIENT_GAME_TRAP_SPRITES_H_
#define CLIENT_GAME_TRAP_SPRITES_H_

#include <chrono>
#include <cstdint>
#include <string>

#include <SDL2pp/SDL2pp.hh>

#include "common/entity/entity_state.h"
#include "common/protocol/game/direction.h"

/*
    Dibuja las trampas (pinches y lanzallamas). Quietas muestran el primer cuadro; cuando
    están activas repiten el resto.
*/
class TrapSprites {
private:
    using Clock = std::chrono::steady_clock;

    struct Sheet {
        SDL2pp::Texture texture;
        int frame_height;
        int frame_count;

        Sheet(SDL2pp::Renderer& renderer, const std::string& path);
    };

    Sheet spikes;
    Sheet flame_right;
    Sheet flame_left;
    Sheet flame_down;

    Sheet& sheet_for(uint8_t sub_type, Direction direction);
    static int current_frame(const Sheet& sheet, bool active);

public:
    explicit TrapSprites(SDL2pp::Renderer& renderer);

    void draw(SDL2pp::Renderer& renderer, uint8_t sub_type, EntityState state, Direction direction,
              int x, int y);
};

#endif  // CLIENT_GAME_TRAP_SPRITES_H_
