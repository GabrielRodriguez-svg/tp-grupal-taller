#ifndef CLIENT_GAME_ENEMY_SPRITES_H_
#define CLIENT_GAME_ENEMY_SPRITES_H_

#include <chrono>
#include <cstdint>
#include <map>
#include <string>
#include <vector>

#include <SDL2pp/SDL2pp.hh>

#include "common/entity/entity_state.h"
#include "common/protocol/game/direction.h"

struct EnemyInfo {
    const char* folder;
    int tile_width;
    int feet_padding;
};

/*
    Dibuja a los enemigos. Cada tipo tiene una hoja por estado (quieto, caminando, atacando,
    herido, muerto).
*/
class EnemySprites {
private:
    using Clock = std::chrono::steady_clock;

    struct Animation {
        SDL2pp::Texture texture;
        int frame_size;
        int frame_count;
        bool repeats;

        Animation(SDL2pp::Renderer& renderer, const std::string& path, bool repeats);
    };

    struct EnemyType {
        std::map<EntityState, Animation> animations;
        int tile_width;
        int feet_padding;

        EnemyType(SDL2pp::Renderer& renderer, const EnemyInfo& info);
    };

    std::vector<EnemyType> types;

    static Animation& animation_for(EnemyType& type, EntityState state);
    static int current_frame(const Animation& animation);

public:
    explicit EnemySprites(SDL2pp::Renderer& renderer);

    void draw(SDL2pp::Renderer& renderer, uint8_t sub_type, EntityState state, Direction direction,
              int x, int y);
};

#endif  // CLIENT_GAME_ENEMY_SPRITES_H_
