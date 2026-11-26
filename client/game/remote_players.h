#ifndef CLIENT_GAME_REMOTE_PLAYERS_H_
#define CLIENT_GAME_REMOTE_PLAYERS_H_

#include <unordered_map>

#include <SDL2pp/SDL2pp.hh>

#include "common/protocol/game/game_operations.h"
#include "game/animated_character.h"
#include "game/camera.h"
#include "game/game_state.h"
#include "lobby/widgets/character_renderer.h"

/*
    Dibuja a los demás jugadores de la zona. Guarda un sprite animado por jugador.
*/
class RemotePlayers {
private:
    SDL2pp::Renderer& renderer;
    const CharacterRenderer& character_renderer;
    std::unordered_map<EntityID, AnimatedCharacter> sprites;

    void drop_departed(const GameState& state);

public:
    RemotePlayers(SDL2pp::Renderer& renderer, const CharacterRenderer& character_renderer);

    void draw(const GameState& state, const Camera& camera, int scale);
};

#endif  // CLIENT_GAME_REMOTE_PLAYERS_H_
