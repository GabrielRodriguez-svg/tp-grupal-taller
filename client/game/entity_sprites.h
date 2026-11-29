#ifndef CLIENT_GAME_ENTITY_SPRITES_H_
#define CLIENT_GAME_ENTITY_SPRITES_H_

#include <chrono>
#include <cstdint>
#include <string>
#include <vector>

#include <SDL2pp/SDL2pp.hh>

#include "common/entity/entity_kind.h"
#include "common/protocol/game/direction.h"

/*
    Describe cómo está armada una hoja de sprites: tamaño de cada cuadro y qué fila
    corresponde a cada dirección. Si mirror_right es true, "derecha" usa la fila de
    "izquierda" espejada.
*/
struct SheetLayout {
    int frame_width;
    int frame_height;
    int row_down;
    int row_up;
    int row_left;
    int row_right;
    bool mirror_right;
};

/*
    Carga las hojas de NPCs y animales una sola vez y dibuja la entidad que le pidan
    según su tipo, subtipo y dirección. Las entidades de un mismo tipo comparten textura.
*/
class EntitySprites {
private:
    using Clock = std::chrono::steady_clock;

    struct Sheet {
        SDL2pp::Texture texture;
        SheetLayout layout;

        Sheet(SDL2pp::Renderer& renderer, const std::string& path, const SheetLayout& layout);
    };

    std::vector<Sheet> npcs;
    Sheet cow;
    Sheet chicken;

    Sheet* sheet_for(EntityKind kind, uint8_t sub_type);
    static int row_for(const SheetLayout& layout, Direction direction);
    static int current_frame(bool moving);

public:
    explicit EntitySprites(SDL2pp::Renderer& renderer);

    void draw(SDL2pp::Renderer& renderer, EntityKind kind, uint8_t sub_type, Direction direction,
              bool moving, int x, int y);
};

#endif  // CLIENT_GAME_ENTITY_SPRITES_H_
