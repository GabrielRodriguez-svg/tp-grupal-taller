#ifndef CLIENT_GAME_REMOTE_PLAYERS_H_
#define CLIENT_GAME_REMOTE_PLAYERS_H_

#include <unordered_map>

#include <SDL2pp/SDL2pp.hh>

#include "common/protocol/game/game_operations.h"
#include "game/animated_character.h"
#include "game/camera.h"
#include "game/draw_queue.h"
#include "game/entity_smoother.h"
#include "game/game_state.h"
#include "game/ui/name_tag.h"
#include "game/ui/text_renderer.h"
#include "lobby/widgets/character_renderer.h"

/*
    Dibuja a los demás jugadores de la zona.
*/
class RemotePlayers {
private:
    struct Remote {
        AnimatedCharacter sprite;
        NameTag name;
    };

    SDL2pp::Renderer& renderer;
    const CharacterRenderer& character_renderer;
    TextRenderer& name_text;
    std::unordered_map<EntityID, Remote> players;

    void drop_departed(const GameState& state);

public:
    RemotePlayers(SDL2pp::Renderer& renderer, const CharacterRenderer& character_renderer,
                  TextRenderer& name_text);

    void enqueue(const GameState& state, const EntitySmoother& smoother, const Camera& camera,
                 int scale, DrawQueue& queue);
};

#endif  // CLIENT_GAME_REMOTE_PLAYERS_H_
