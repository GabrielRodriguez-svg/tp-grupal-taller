#ifndef CLIENT_GAME_HOUSE_RENDERER_H_
#define CLIENT_GAME_HOUSE_RENDERER_H_

#include <vector>

#include <SDL2pp/SDL2pp.hh>

#include "game/camera.h"
#include "game/draw_queue.h"
#include "game/house_finder.h"

/*
    Dibuja las casas de la zona con el sprite de una cabaña, estirado al rectángulo de la casa.
*/
class HouseRenderer {
private:
    SDL2pp::Renderer& renderer;
    SDL2pp::Texture cabins;

public:
    explicit HouseRenderer(SDL2pp::Renderer& renderer);

    void enqueue(const std::vector<HouseArea>& houses, const Camera& camera, DrawQueue& queue);
};

#endif  // CLIENT_GAME_HOUSE_RENDERER_H_
