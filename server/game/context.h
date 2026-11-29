#ifndef __CONTEXT_H__
#define __CONTEXT_H__

class Player;
class World;
class TilePosition;

struct Context {
    Player& player;  // el jugador que lo realizó
    World& world;
    TilePosition& tile_target;


    Context(Player& player, World& world, TilePosition& tile_target):
            player(player), world(world), tile_target(tile_target) {}
};

#endif  // __CONTEXT_H__
