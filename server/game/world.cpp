#include "world.h"

World::World(const MapGame& static_map, RuntimeMap&& dynamic_map):
        static_map(static_map), dynamic_map(std::move(dynamic_map)) {}
