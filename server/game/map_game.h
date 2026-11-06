#ifndef __MAP_GAME_H__
#define __MAP_GAME_H__

#include <map>
#include <vector>

#include "map/tile.h"

#include "animal.h"
#include "casilla.h"
#include "plant.h"

class MapGame {
private:
    std::vector<std::vector<Tile>> tiles;

    // se podria unificar en una clase entidad
    std::map<Casilla, Plant> plants;
    std::map<Casilla, Animal> animals;

public:
    void plant(Casilla casilla, Plant plant);

    void set_animal(Casilla casilla, Animal animal);

    std::vector<Animal> get_animals();

    std::vector<Plant> get_plants();

    std::vector<std::vector<Tile>> get_tiles();
};

#endif  // __MAP_GAME_H__
