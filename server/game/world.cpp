#include "world.h"

#include "map/tile_position.h"

#include "action_result_game.h"
#include "placed_decoration.h"

World::World(const GameMap& static_map, RuntimeMap&& dynamic_map):
        static_map(static_map), dynamic_map(std::move(dynamic_map)) {}


/*

    Private

*/

const bool World::is_placeable(const ZoneType& zone, const SubzoneID& subzone,
                               const TilePosition& position) const {

    auto& static_zone = static_map.get_zone(zone);

    auto tile_gr =
            static_zone.get_tile(subzone, LayerType::GROUND, position.get_x(), position.get_y())
                    .get_type();
    auto tile_str =
            static_zone.get_tile(subzone, LayerType::STRUCTURES, position.get_x(), position.get_y())
                    .get_type();
    auto tile_obj =
            static_zone.get_tile(subzone, LayerType::OBJECTS, position.get_x(), position.get_y())
                    .get_type();

    auto tile_gr_prop = properties.get_tile_property(tile_gr);
    // si en la capa ground no es placeable, o que el tipo de tile de estructuras no sea empty
    // o que la capa de estructuras de object no sea empty
    if (!tile_gr_prop.is_placeable || tile_str != TileType::EMPTY || tile_obj != TileType::EMPTY) {
        return false;
    }
    return true;
}

/*

    Public

*/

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

    if (!dynamic_zone.needs_water(position, now)) {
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
    double luck = roll_luck(generator);
    auto&& ptr = dynamic_zone.harvest(position, now, luck);

    if (ptr == nullptr) {
        act = ActionResultGame::NOT_READY;
    }

    return std::make_pair(act, std::move(ptr));
}


ActionResultGame World::place_decoration(const ZoneType& zone, const TilePosition& position,
                                         const std::unique_ptr<Decoration>& decoration) {

    if (zone != ZoneType::FARM && zone != ZoneType::HOUSE) {
        return ActionResultGame::NOT_ALLOWED_HERE;
    }

    if (decoration == nullptr) {
        return ActionResultGame::INVALID_TARGET;
    }

    // verificación estática
    auto& static_zone = static_map.get_zone(zone);
    if (!static_zone.is_in_range(position.get_x(), position.get_y())) {
        return ActionResultGame::INVALID_TARGET;
    }


    if (!is_placeable(zone, 0, position)) {
        return ActionResultGame::INVALID_TARGET;
    }
    // verificación de zona dinámica

    auto& dynamic_zone = dynamic_map.get_zone(zone);

    auto placed_decoration_obj =
            PlacedDecoration(static_cast<PlacedDecorationType>(decoration->get_type()));
    bool is_placed = dynamic_zone.set_tile_content(position, std::move(placed_decoration_obj));

    return is_placed ? ActionResultGame::OK : ActionResultGame::INVALID_TARGET;
}


ActionResultGame World::place_chest(const ZoneType& zone, const TilePosition& position) {
    if (zone != ZoneType::FARM) {
        return ActionResultGame::NOT_ALLOWED_HERE;
    }

    // to do

    return ActionResultGame::OK;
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

    auto prop_gr = properties.get_tile_property(tile_gr.get_type());
    auto prop_str = properties.get_tile_property(tile_str.get_type());
    auto prop_obj = properties.get_tile_property(tile_obj.get_type());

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

std::vector<TileRuntimeInfo> World::get_runtime_zone(const ZoneType& zone,
                                                     int current_time_minutes) const {
    return get_runtime_zone(zone, 0, current_time_minutes);
}

std::vector<TileRuntimeInfo> World::get_runtime_zone(const ZoneType& zone, const SubzoneID& subzone,
                                                     int current_time_minutes) const {
    return subzone == 0 ? dynamic_map.get_zone(zone).get_tiles_info(current_time_minutes) :
                          dynamic_map.get_zone(zone).get_tiles_info(subzone, current_time_minutes);
}

const Dimension& World::get_zone_dimensions(const ZoneType& zone) const {
    return static_map.get_zone(zone).get_dimensions();
}


const TriggerTarget& World::get_trigger_target(const ZoneType& zone, const SubzoneID& subzone,
                                               const uint16_t x_tile_pos,
                                               const uint16_t y_tile_pos) const {
    return static_map.get_trigger_target(zone, subzone, TilePosition(x_tile_pos, y_tile_pos));
}

bool World::has_trigger(const ZoneType& zone, const SubzoneID& subzone, const uint16_t x_tile_pos,
                        const uint16_t y_tile_pos) const {
    return static_map.has_trigger(zone, subzone, TilePosition(x_tile_pos, y_tile_pos));
}
