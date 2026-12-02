#include "game.h"

#include <algorithm>
#include <cmath>
#include <cstdint>
#include <functional>
#include <map>
#include <memory>
#include <stdexcept>
#include <string>
#include <utility>
#include <vector>

#include "common/constants.h"
#include "common/entity/entity_info.h"
#include "common/entity/entity_kind.h"
#include "common/entity/entity_removed_reason.h"
#include "common/map/zone_type.h"
#include "common/protocol/game/client_to_server/client_msg.h"
#include "common/protocol/game/server_to_client/entity_added.h"
#include "common/protocol/game/server_to_client/entity_removed.h"
#include "common/protocol/game/server_to_client/server_msg.h"
#include "common/protocol/lobby/appearance_dto.h"
#include "common/queue.h"
#include "entity/position.h"
#include "server/game/client_message_handler.h"
#include "server/game/code_generator.h"
#include "server/game/configuration.h"
#include "server/game/entity/collision_checker.h"
#include "server/game/entity/player/player.h"
#include "server/game/entity/rectangle.h"
#include "server/game/inventory/inventory.h"
#include "server/game/inventory/item/tool/pickaxe.h"
#include "server/game/inventory/item/tool/shovel.h"
#include "server/game/inventory/item/tool/sword.h"
#include "server/game/inventory/item/tool/watering_can.h"
#include "server/game/map/game_map.h"
#include "server/game/map/runtime/runtime_map.h"
#include "server/game/map/tile_position.h"
#include "server/game/map/zone_location.h"
#include "server/game/market/market.h"
#include "server/game/random_generator.h"

Game::Game(const std::string& name, const std::string& creator_name, const GameMap& game_map,
           RuntimeMap&& run_map, CodeGenerator& code_generator, Configuration& configuration,
           RandomGenerator& generator):
        receiver(std::make_shared<Queue<ClientMessage>>()),
        generator(generator),
        code_generator(code_generator),
        configuration(configuration),
        clock(configuration.game_config.game_speed_seconds * TICKS_PER_SECOND / DAY_LENGTH_MINUTES),
        market(configuration.prices_config, configuration.quality_config),
        world(game_map, std::move(run_map), clock, generator, id_generator,
              &configuration.enemies_config, &configuration.trap_config),
        collision_checker(world),
        game_name(name),
        creator_name(creator_name),
        map_id(game_map.get_id()) {
    for (const auto& [id, entity]: world.get_entities()) {
        all_entities.emplace(id, entity.get());
    }
}

/* HELPERS */

Inventory Game::make_default_inventory() {
    auto&& inventory = Inventory();
    inventory.add_item(std::make_unique<Sword>(), ONE_UNIT);
    inventory.add_item(std::make_unique<Shovel>(), ONE_UNIT);
    inventory.add_item(std::make_unique<Pickaxe>(), ONE_UNIT);
    inventory.add_item(std::make_unique<WateringCan>(), ONE_UNIT);
    return inventory;
}

ZoneLocation Game::default_location() { return ZoneLocation{.zone = ZoneType::FARM, .subzone = 0}; }

Position Game::random_player_spawn_position() {
    const auto& dimensions = world.get_zone_dimensions(ZoneType::FARM, 0);
    const auto max_x = static_cast<float>(dimensions.get_width()) - PLAYER_WIDTH;
    const auto max_y = static_cast<float>(dimensions.get_height()) - PLAYER_HEIGHT;
    if (max_x < 0 || max_y < 0) {
        throw std::runtime_error("la granja no tiene espacio para ubicar al jugador");
    }

    for (int attempt = 0; attempt < MAX_RANDOM_SPAWN_ATTEMPTS; ++attempt) {
        const Position candidate(static_cast<float>(generator.get_random_real(0, max_x)),
                                 static_cast<float>(generator.get_random_real(0, max_y)));
        const auto hitbox = Rectangle{.width = PLAYER_WIDTH,
                                      .height = PLAYER_HEIGHT,
                                      .x = candidate.get_x(),
                                      .y = candidate.get_y()};
        const auto first_tile_x = static_cast<uint16_t>(std::floor(hitbox.x));
        const auto last_tile_x = static_cast<uint16_t>(std::ceil(hitbox.x + hitbox.width) - 1);
        const auto first_tile_y = static_cast<uint16_t>(std::floor(hitbox.y));
        const auto last_tile_y = static_cast<uint16_t>(std::ceil(hitbox.y + hitbox.height) - 1);

        bool blocked = world.has_trigger(ZoneType::FARM, 0, first_tile_x, first_tile_y);
        for (auto y = first_tile_y; !blocked && y <= last_tile_y; ++y) {
            for (auto x = first_tile_x; x <= last_tile_x; ++x) {
                if (world.is_tile_blocking(ZoneType::FARM, 0, x, y)) {
                    blocked = true;
                    break;
                }
            }
        }
        if (blocked || !world.get_obstacle_hitboxes(ZoneType::FARM, 0, hitbox).empty()) {
            continue;
        }

        const auto overlaps_player =
                std::any_of(all_entities.begin(), all_entities.end(), [&hitbox](const auto& entry) {
                    const auto* other = entry.second;
                    return other->get_kind() == EntityKind::PLAYER &&
                           other->get_location() ==
                                   ZoneLocation{.zone = ZoneType::FARM, .subzone = 0} &&
                           hitbox.intersects(other->local_hitbox());
                });
        if (!overlaps_player) {
            return candidate;
        }
    }

    throw std::runtime_error("no se encontro una posicion libre para el jugador en la granja");
}

uint32_t Game::get_random_wallet_amount() { return generator.get_random_int(0, 100); }

PlayerInfo Game::get_player_info(const std::string& name, const Player& player) {
    auto appear = player.get_appearance();
    auto appear_dto = AppearanceDTO(appear.get_hair(), appear.get_hair_color(),
                                    appear.get_accessory(), appear.get_hat(), appear.get_pants(),
                                    appear.get_pants_color(), appear.get_shirt());

    return PlayerInfo(name, std::move(appear_dto));
}

void Game::remove_dungeon_entities_from_snapshot(const ZoneLocation& location) {
    for (auto entity = all_entities.begin(); entity != all_entities.end();) {
        const auto* current = entity->second;
        if (current->get_location() == location &&
            (current->get_kind() == EntityKind::ENEMY ||
             current->get_kind() == EntityKind::PROJECTILE)) {
            entity = all_entities.erase(entity);
        } else {
            ++entity;
        }
    }
}

void Game::process_switched_zone(const std::string& player_name, Player& player) {
    const auto previous_location = player.get_actual_location();
    auto& location = player.get_actual_location();
    auto tile_position = player.get_tile_position();

    const auto skull_encounter = active_skull_encounters.find(player.get_id());
    if (previous_location.zone == ZoneType::DUNGEON &&
        skull_encounter != active_skull_encounters.end() &&
        skull_encounter->second == previous_location.subzone) {
        if (!damaged_during_skull_encounter.contains(player.get_id()) &&
            community_center.record_skull_survival()) {
            complete_center_set(SetType::FIGHT_SET);
        }
        active_skull_encounters.erase(skull_encounter);
        damaged_during_skull_encounter.erase(player.get_id());
    }

    const auto& target = world.get_trigger_target(location.zone, location.subzone,
                                                  tile_position.get_x(), tile_position.get_y());

    broadcast(ServerMessage(EntityRemovedDTO(player.get_id(), EntityRemovedReason::LEFT_ZONE)),
              [&previous_location](const Player& other_player) {
                  return other_player.get_actual_location() == previous_location;
              });

    if (location.zone != ZoneType::DUNGEON && target.get_zone() == ZoneType::DUNGEON) {
        const TriggerTarget dungeon_entry(ZoneType::DUNGEON, target.get_subzone(),
                                          TilePosition(target.get_x(), target.get_y()));
        player.change_zone(dungeon_entry);
    } else {
        player.change_zone(target);
    }

    const auto new_location = player.get_actual_location();
    if (new_location.zone == ZoneType::DUNGEON) {
        world.spawn_dungeon_enemies(new_location.subzone);
        if (world.has_skull(new_location.subzone)) {
            active_skull_encounters[player.get_id()] = new_location.subzone;
            damaged_during_skull_encounter.erase(player.get_id());
        }
    }

    if (previous_location.zone == ZoneType::DUNGEON &&
        std::none_of(players.begin(), players.end(),
                     [&player_name, &previous_location](const auto& entry) {
                         return entry.first != player_name && entry.second.second.connected() &&
                                entry.second.second.get_actual_location() == previous_location;
                     })) {
        remove_dungeon_entities_from_snapshot(previous_location);
        world.reset_dungeon_room(previous_location.subzone);
    }

    const auto& queue = players.at(player_name).first;
    send_zone_info(new_location, queue);
    send_zone_state(new_location, queue);
    if (new_location.zone == ZoneType::DUNGEON) {
        for (const auto& [id, entity]: world.get_entities()) {
            const auto [_, inserted] = all_entities.emplace(id, entity.get());
            if (!inserted || !(entity->get_location() == new_location)) {
                continue;
            }
            auto info =
                    AllEntityInfo(entity->get_id(), entity->get_kind(), entity->get_subtype(),
                                  entity->get_position().get_x(), entity->get_position().get_y(),
                                  entity->get_direction(), entity->get_state(), entity->flags());
            broadcast(ServerMessage(EntityAddedDTO(std::move(info))),
                      [&new_location, &player](const Player& other_player) {
                          return other_player.get_id() != player.get_id() &&
                                 other_player.get_actual_location() == new_location;
                      });
        }
    }
    send_entities_added(new_location, queue);

    auto player_info = AllEntityInfo(player.get_id(), player.get_kind(), player.get_subtype(),
                                     player.get_position().get_x(), player.get_position().get_y(),
                                     player.get_direction(), player.get_state(), player.flags(),
                                     get_player_info(player.get_name(), player));
    broadcast(ServerMessage(EntityAddedDTO(std::move(player_info))),
              [&new_location, &player](const Player& other_player) {
                  return other_player.get_id() != player.get_id() &&
                         other_player.get_actual_location() == new_location;
              });
}

void Game::broadcast(const ServerMessage& message,
                     const std::function<bool(const Player&)>& filter) {
    std::vector<std::string> failed_sends{};  // para guardar los nombres de los jugadores a los que
                                              // no se les pudo avisar que se desconectó

    for (const auto& [player_name, client]: players) {
        auto& player = client.second;

        if (!player.connected()) {
            continue;  // si no está conectado, no le mandamos mensaje
        }

        if (!filter(player)) {
            continue;  // si el filtro devuelve false, no le andamos el mensaje
        }

        try {
            client.first->push(message);
        } catch (const ClosedQueue&) {
            failed_sends.push_back(player_name);  // si no se pudo avisar a un jugador, lo guardamos
                                                  // para desconectarlo
        }
    }

    for (const auto& player_name: failed_sends) {
        disconnect(player_name);
    }
}

void Game::send_to(const std::string& name, ServerMessage&& msg) {
    const auto& it = players.find(name);
    if (it != players.end()) {
        auto& player = it->second.second;
        if (!player.connected()) {
            return;
        }
        try {
            it->second.first->push(msg);
        } catch (const ClosedQueue&) {
            disconnect(name);
        }
    }
}
