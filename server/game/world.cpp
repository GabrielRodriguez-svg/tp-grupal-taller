#include "world.h"

World::World(const GameMap& static_map, RuntimeMap&& dynamic_map):
        static_map(static_map), dynamic_map(std::move(dynamic_map)) {}

ActionResultGame World::till(const ZoneType& zone, const TilePosition& position) {
    if (zone != ZoneType::FARM) {
        return ActionResultGame::NOT_ALLOWED_HERE;
    }

    auto& static_zone = static_map.get_zone(zone);
    auto& dynamic_zone = dynamic_map.get_zone(zone);

    if (!static_zone.is_in_range(position.get_x(), position.get_y())) {
        return ActionResultGame::INVALID_TARGET;
    }

    auto& static_tile =
            static_zone.get_tile(0, LayerType::GROUND, position.get_x(), position.get_y());

    if (static_tile.get_type() != TileType::SOIL) {
        return ActionResultGame::INVALID_TARGET;
    }
    dynamic_zone.till(position);
    return ActionResultGame::OK;
}

ActionResultGame World::plant(const ZoneType& zone, const TilePosition& position,
                              const std::unique_ptr<Seed>& seed) {
    if (zone != ZoneType::FARM) {
        return ActionResultGame::NOT_ALLOWED_HERE;
    }

    auto& static_zone = static_map.get_zone(zone);
    auto& dynamic_zone = dynamic_map.get_zone(zone);

    // si la posición no está en el rango o el suelo no es trabajable
    if (!static_zone.is_in_range(position.get_x(), position.get_y()) ||
        static_zone.get_tile(0, LayerType::GROUND, position.get_x(), position.get_y()).get_type() !=
                TileType::SOIL) {
        return ActionResultGame::INVALID_TARGET;
    }

    // si el suelo no fue trabajado, todavia no se puede plantar
    if (!dynamic_zone.is_tilled(position)) {
        return ActionResultGame::NOT_READY;
    }

    // si no se pudó setear es porque ese tile ya estaba ocupada
    if (!dynamic_zone.set_tile_content(position, Plant(seed->get_seed_type()))) {
        return ActionResultGame::INVALID_TARGET;
    }

    return ActionResultGame::OK;
}

ActionResultGame World::water_plant(const ZoneType& zone, const TilePosition& position, int now) {
    if (zone != ZoneType::FARM) {
        return ActionResultGame::NOT_ALLOWED_HERE;
    }

    auto& static_zone = static_map.get_zone(zone);
    auto& dynamic_zone = dynamic_map.get_zone(zone);

    // si la posición no está en el rango o el suelo no es trabajable
    // esto debido a que si era una posición invalida del tile, no es de tipo SOIL y por lo tanto
    // no puede haber una planta ahí mismo.
    if (!static_zone.is_in_range(position.get_x(), position.get_y()) ||
        static_zone.get_tile(0, LayerType::GROUND, position.get_x(), position.get_y()).get_type() !=
                TileType::SOIL) {
        return ActionResultGame::INVALID_TARGET;
    }

    if (!dynamic_zone.has_plant(position)) {
        return ActionResultGame::INVALID_TARGET;
    }

    if (!dynamic_zone.needs_water(position)) {
        return ActionResultGame::NOT_READY;
    }

    dynamic_zone.water_plant(position, now);
    return ActionResultGame::OK;
}


std::pair<ActionResultGame, std::unique_ptr<Crop>> World::harvest(const ZoneType& zone,
                                                                  const TilePosition& position,
                                                                  int now) {
    if (zone != ZoneType::FARM) {
        return std::make_pair(ActionResultGame::NOT_ALLOWED_HERE, nullptr);
    }

    auto& static_zone = static_map.get_zone(zone);
    auto& dynamic_zone = dynamic_map.get_zone(zone);

    // si la posición no está en el rango o el suelo no es trabajable
    // esto debido a que si era una posición invalida del tile, no es de tipo SOIL y por lo tanto
    // no puede haber una planta ahí mismo.
    if (!static_zone.is_in_range(position.get_x(), position.get_y()) ||
        static_zone.get_tile(0, LayerType::GROUND, position.get_x(), position.get_y()).get_type() !=
                TileType::SOIL) {
        return std::make_pair(ActionResultGame::INVALID_TARGET, nullptr);
    }

    if (!dynamic_zone.has_plant(position)) {
        return std::make_pair(ActionResultGame::INVALID_TARGET, nullptr);
    }

    ActionResultGame act = ActionResultGame::OK;
    auto&& ptr = dynamic_zone.harvest(position);

    if (ptr == nullptr) {
        act = ActionResultGame::NOT_READY;
    }

    return std::make_pair(act, std::move(ptr));
}


bool World::is_walkable(const ZoneType& zone, const SubzoneID& subzone,
                        const TilePosition& position) const {
    auto& static_zone = static_map.get_zone(zone);
    if (!static_zone.is_in_range(position.get_x(), position.get_y())) {
        return false;
    }
    auto& tile_gr =
            static_zone.get_tile(subzone, LayerType::GROUND, position.get_x(), position.get_y());
    auto& tile_str = static_zone.get_tile(subzone, LayerType::STRUCTURES, position.get_x(),
                                          position.get_y());
    auto& tile_obj =
            static_zone.get_tile(subzone, LayerType::OBJECTS, position.get_x(), position.get_y());

    auto prop_gr = tile_properties.get_property(tile_gr.get_type());
    auto prop_str = tile_properties.get_property(tile_str.get_type());
    auto prop_obj = tile_properties.get_property(tile_obj.get_type());

    if (prop_gr.is_solid || prop_str.is_solid || prop_obj.is_solid) {
        return false;
    }

    auto& dynamic_zone = dynamic_map.get_zone(zone).get_subzone().get_tile(position);
    if (!std::holds_alternative<std::monostate>(dynamic_zone.content)) {
        return false;
    }

    return true;
}

std::vector<LayerInfo> World::get_static_zone(const ZoneType& zone) const {
    return get_static_zone(zone, 0);
}

std::vector<LayerInfo> World::get_static_zone(const ZoneType& zone,
                                              const SubzoneID& subzone) const {
    return static_map.get_layers_info(zone, subzone);
}
