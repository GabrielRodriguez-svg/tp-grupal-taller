#include <memory>
#include <utility>

#include "common/map/layer_type.h"
#include "common/map/tile_type.h"
#include "common/map/zone_type.h"
#include "common/protocol/inventory/decoration_type.h"
#include "map/tile_position.h"
#include "server/game/entity/collision_checker.h"
#include "server/game/game_clock.h"
#include "server/game/inventory/chest.h"
#include "server/game/inventory/item/crop/crop.h"
#include "server/game/inventory/item/decoration/decoration.h"
#include "server/game/inventory/item/seed/seed.h"
#include "server/game/map/game_map.h"
#include "server/game/map/zone_location.h"
#include "server/game/plant/plant.h"
#include "server/game/random_generator.h"
#include "server/game/world_events.h"

#include "action_result_game.h"
#include "placed_decoration.h"
#include "world.h"


ActionResultGame World::till(const ZoneType& zone, const TilePosition& position) {
    if (zone != ZoneType::FARM) {
        return ActionResultGame::NOT_ALLOWED_HERE;
    }

    auto& static_zone = static_map.get_zone(zone);
    auto& farm = dynamic_map.farm();


    if (!static_zone.is_in_range(position.get_x(), position.get_y())) {
        return ActionResultGame::INVALID_TARGET;
    }

    auto& static_tile =
            static_zone.get_tile(0, LayerType::GROUND, position.get_x(), position.get_y());

    if (static_tile.get_type() != TileType::SOIL) {
        return ActionResultGame::INVALID_TARGET;
    }
    if (farm.till(position)) {
        auto info_tile = farm.get_tile_info(position, clock.minutes_of_day());
        world_events.emplace_back(TileChangedEvent{
                .location = ZoneLocation{.zone = zone, .subzone = 0}, .tile = info_tile});
        return ActionResultGame::OK;
    } else {
        return ActionResultGame::NOT_READY;
    }
}

ActionResultGame World::plant(const ZoneType& zone, const TilePosition& position,
                              const std::unique_ptr<Seed>& seed) {
    if (zone != ZoneType::FARM) {
        return ActionResultGame::NOT_ALLOWED_HERE;
    }

    auto& static_zone = static_map.get_zone(zone);
    auto& farm = dynamic_map.farm();

    // si la posición no está en el rango o el suelo no es trabajable
    if (!static_zone.is_in_range(position.get_x(), position.get_y()) ||
        static_zone.get_tile(0, LayerType::GROUND, position.get_x(), position.get_y()).get_type() !=
                TileType::SOIL) {
        return ActionResultGame::INVALID_TARGET;
    }

    // si el suelo no fue trabajado, todavia no se puede plantar
    if (!farm.is_tilled(position)) {
        return ActionResultGame::NOT_READY;
    }

    // si no se pudó setear es porque ese tile ya estaba ocupada
    if (!farm.set_tile_content(position, Plant(seed->get_seed_type()))) {
        return ActionResultGame::INVALID_TARGET;
    }
    // se pudo setear la planta, entonces avisamos con el evento
    auto info_tile = farm.get_tile_info(position, clock.minutes_of_day());
    world_events.emplace_back(TileChangedEvent{.location = ZoneLocation{.zone = zone, .subzone = 0},
                                               .tile = info_tile});

    return ActionResultGame::OK;
}

ActionResultGame World::water_plant(const ZoneType& zone, const TilePosition& position) {
    if (zone != ZoneType::FARM) {
        return ActionResultGame::NOT_ALLOWED_HERE;
    }

    auto& static_zone = static_map.get_zone(zone);

    auto& farm = dynamic_map.farm();

    // si la posición no está en el rango o el suelo no es trabajable
    // esto debido a que si era una posición invalida del tile, no es de tipo SOIL y por lo tanto
    // no puede haber una planta ahí mismo.
    if (!static_zone.is_in_range(position.get_x(), position.get_y()) ||
        static_zone.get_tile(0, LayerType::GROUND, position.get_x(), position.get_y()).get_type() !=
                TileType::SOIL) {
        return ActionResultGame::INVALID_TARGET;
    }

    if (!farm.has_plant(position)) {
        return ActionResultGame::INVALID_TARGET;
    }

    if (!farm.water_plant(position, clock.minutes_of_day())) {
        return ActionResultGame::NOT_READY;
    }

    auto info_tile = farm.get_tile_info(position, clock.minutes_of_day());
    world_events.emplace_back(TileChangedEvent{.location = ZoneLocation{.zone = zone, .subzone = 0},
                                               .tile = info_tile});

    return ActionResultGame::OK;
}


std::pair<ActionResultGame, std::unique_ptr<Crop>> World::harvest(const ZoneType& zone,
                                                                  const TilePosition& position) {
    if (zone != ZoneType::FARM) {
        return std::make_pair(ActionResultGame::NOT_ALLOWED_HERE, nullptr);
    }

    auto& static_zone = static_map.get_zone(zone);
    auto& farm = dynamic_map.farm();

    // si la posición no está en el rango o el suelo no es trabajable
    // esto debido a que si era una posición invalida del tile, no es de tipo SOIL y por lo tanto
    // no puede haber una planta ahí mismo.
    if (!static_zone.is_in_range(position.get_x(), position.get_y()) ||
        static_zone.get_tile(0, LayerType::GROUND, position.get_x(), position.get_y()).get_type() !=
                TileType::SOIL) {
        return std::make_pair(ActionResultGame::INVALID_TARGET, nullptr);
    }

    if (!farm.has_plant(position)) {
        return std::make_pair(ActionResultGame::INVALID_TARGET, nullptr);
    }

    ActionResultGame act = ActionResultGame::OK;
    double luck = generator.get_random_real(0.0, 1.0);
    auto&& ptr = farm.harvest(position, clock.minutes_of_day(), luck);

    if (ptr == nullptr) {
        act = ActionResultGame::NOT_READY;
    } else {
        auto info_tile = farm.get_tile_info(position, clock.minutes_of_day());
        world_events.emplace_back(TileChangedEvent{
                .location = ZoneLocation{.zone = zone, .subzone = 0}, .tile = info_tile});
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

    auto& act_subzone = zone == ZoneType::FARM ? dynamic_map.farm() : dynamic_map.house();

    auto placed_decoration_obj =
            PlacedDecoration(static_cast<PlacedDecorationType>(decoration->get_type()));
    bool is_placed = act_subzone.set_tile_content(position, std::move(placed_decoration_obj));

    if (is_placed) {
        auto info_tile = act_subzone.get_tile_info(position, clock.minutes_of_day());
        world_events.emplace_back(TileChangedEvent{
                .location = ZoneLocation{.zone = zone, .subzone = 0}, .tile = info_tile});
    }

    return is_placed ? ActionResultGame::OK : ActionResultGame::INVALID_TARGET;
}

ActionResultGame World::place_chest(const ZoneType& zone, const TilePosition& position) {
    if (zone != ZoneType::FARM) {
        return ActionResultGame::NOT_ALLOWED_HERE;
    }

    // verificación estática
    auto& static_zone = static_map.get_zone(zone);
    if (!static_zone.is_in_range(position.get_x(), position.get_y())) {
        return ActionResultGame::INVALID_TARGET;
    }

    if (!is_placeable(zone, 0, position)) {
        return ActionResultGame::INVALID_TARGET;
    }

    auto& farm = dynamic_map.farm();
    auto is_placed = farm.set_tile_content(position, Chest());
    if (is_placed) {
        auto info_tile = farm.get_tile_info(position, clock.minutes_of_day());
        world_events.emplace_back(TileChangedEvent{
                .location = ZoneLocation{.zone = zone, .subzone = 0}, .tile = info_tile});
    }
    return is_placed ? ActionResultGame::OK : ActionResultGame::INVALID_TARGET;
}
