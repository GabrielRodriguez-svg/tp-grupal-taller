#include <functional>
#include <map>
#include <memory>
#include <utility>
#include <variant>
#include <vector>

#include "common/entity/entity_info.h"
#include "common/entity/entity_kind.h"
#include "common/entity/entity_removed_reason.h"
#include "common/map/tile_info.h"
#include "common/protocol/game/client_to_server/client_msg.h"
#include "common/protocol/game/game_operations.h"
#include "common/protocol/game/server_to_client/clock.h"
#include "common/protocol/game/server_to_client/entity_added.h"
#include "common/protocol/game/server_to_client/entity_removed.h"
#include "common/protocol/game/server_to_client/server_msg.h"
#include "common/protocol/game/server_to_client/tiles_changed.h"
#include "entity/position.h"
#include "server/game/client_message_handler.h"
#include "server/game/entity/collision_checker.h"
#include "server/game/entity/player/player.h"
#include "server/game/map/tile_position.h"
#include "server/game/map/zone_location.h"
#include "server/game/world_events.h"

#include "game.h"

/* GENERAL ACTIONS TO GAME */

void Game::update_entities() {
    std::vector<Player*> active_players;

    for (auto& [_, client]: players) {
        if (client.second.connected()) {
            active_players.push_back(&client.second);
        }
    }

    // Guardamos las ubicaciones anteriores para detectar eliminaciones
    // que no hayan generado eventos.
    std::map<EntityID, ZoneLocation> previous_world_entities;

    for (const auto& [id, entity]: world.get_entities()) {
        previous_world_entities.emplace(id, entity->get_location());
    }

    // Actualizamos el mundo.
    world.update(collision_checker, active_players);

    // Procesamos los eventos generados durante la actualización.
    for (const auto& event: world.take_events()) {

        if (const auto* changed = std::get_if<TileChangedEvent>(&event)) {
            std::vector<TileRuntimeInfo> changed_tiles{changed->tile};
            const auto location = changed->location;

            broadcast(ServerMessage(TilesChangedDTO(std::move(changed_tiles))),
                      [&location](const Player& player) {
                          return player.get_actual_location() == location;
                      });

        } else if (const auto* removed = std::get_if<EntityRemovedEvent>(&event)) {

            // Si la entidad estaba registrada, la eliminamos del índice.
            // Esto también evita notificaciones duplicadas en el recorrido posterior.
            if (all_entities.erase(removed->id) == 0) {
                continue;
            }

            const auto location = removed->location;

            broadcast(ServerMessage(EntityRemovedDTO(removed->id, removed->reason)),
                      [&location](const Player& player) {
                          return player.get_actual_location() == location;
                      });

        } else if (const auto* trap = std::get_if<TrapActivatedEvent>(&event)) {

            auto it = std::find_if(active_players.begin(), active_players.end(),
                                   [&](const auto* player) {
                                       return player->get_id() == trap->player_id &&
                                              player->get_actual_location() == trap->location;
                                   });

            if (it != active_players.end()) {
                auto* player = *it;
                player->take_damage(trap->damage);
                send_self_stats(player->get_name());
            }

        } else if (const auto* killed = std::get_if<EnemyKilledEvent>(&event)) {

            if (community_center.record_enemy_kill(killed->type, killed->room, killed->group_id,
                                                   killed->id)) {

                complete_center_set(SetType::FIGHT_SET);
            }

        } else if (const auto* damage = std::get_if<EnemyDamageEvent>(&event)) {

            const auto damaged_player =
                    std::find_if(players.begin(), players.end(), [damage](const auto& entry) {
                        return entry.second.second.get_id() == damage->player_id;
                    });

            if (damaged_player != players.end() && damaged_player->second.second.connected()) {

                send_self_stats(damaged_player->first);
            }

            const auto encounter = active_skull_encounters.find(damage->player_id);

            if (encounter != active_skull_encounters.end() && encounter->second == damage->room) {

                damaged_during_skull_encounter.insert(damage->player_id);
            }

        } else if (const auto* spawned = std::get_if<EntitySpawnedEvent>(&event)) {

            const auto entity = world.get_entities().find(spawned->info.entity);

            // Puede haber sido eliminada durante el mismo World::update().
            if (entity == world.get_entities().end()) {
                continue;
            }

            const auto [_, inserted] = all_entities.emplace(entity->first, entity->second.get());

            if (!inserted) {
                continue;
            }

            auto info = spawned->info;
            const auto location = spawned->location;

            broadcast(ServerMessage(EntityAddedDTO(std::move(info))),
                      [&location](const Player& player) {
                          return player.get_actual_location() == location;
                      });
        }
    }

    // Registramos entidades nuevas que no hayan generado EntitySpawnedEvent.
    for (const auto& [id, entity]: world.get_entities()) {

        const auto [_, inserted] = all_entities.emplace(id, entity.get());

        if (!inserted || previous_world_entities.contains(id)) {
            continue;
        }

        const auto location = entity->get_location();

        auto info = AllEntityInfo(entity->get_id(), entity->get_kind(), entity->get_subtype(),
                                  entity->get_position().get_x(), entity->get_position().get_y(),
                                  entity->get_direction(), entity->get_state(), entity->flags());

        broadcast(ServerMessage(EntityAddedDTO(std::move(info))),
                  [&location](const Player& player) {
                      return player.get_actual_location() == location;
                  });
    }

    // Detectamos entidades eliminadas sin un evento correspondiente.
    for (const auto& [id, location]: previous_world_entities) {

        if (world.get_entities().contains(id)) {
            continue;
        }

        // Si ya fue eliminada al procesar un evento, no volvemos a notificar.
        if (all_entities.erase(id) == 0) {
            continue;
        }

        broadcast(ServerMessage(EntityRemovedDTO(id, EntityRemovedReason::DIED)),
                  [&location](const Player& player) {
                      return player.get_actual_location() == location;
                  });
    }

    // Actualizamos las entidades que no administra World::update().
    for (const auto& [_, entity]: all_entities) {

        const auto kind = entity->get_kind();

        if (kind == EntityKind::PLAYER || kind == EntityKind::ENEMY ||
            kind == EntityKind::PROJECTILE || kind == EntityKind::TRAP) {
            continue;
        }

        entity->update(collision_checker);
    }

    retry_pending_seed_rewards();
}

void Game::update_players() {
    for (auto& entry: players) {
        auto& player = entry.second.second;

        if (!player.connected()) {
            continue;
        }

        player.update(collision_checker);
    }
}

void Game::process_commands() {
    ClientMessage msg;

    while (receiver->try_pop(msg)) {
        const auto it = players.find(msg.player);

        if (it == players.end()) {
            continue;
        }

        auto& player = it->second.second;

        if (!player.connected()) {
            continue;
        }

        ClientMessageHandler handler(*this, msg.player);
        std::visit(handler, msg.message);
    }
}

void Game::notify_players() {
    for (auto& [player_name, client]: players) {
        auto& player = client.second;

        if (!player.connected()) {
            continue;
        }

        const auto& location = player.get_actual_location();
        const auto tile_position = player.get_tile_position();

        if (world.has_trigger(location.zone, location.subzone, tile_position.get_x(),
                              tile_position.get_y())) {
            process_switched_zone(player_name, player);
        }

        // si está suscripto
        if (player.subscribed_to_world_map()) {
            send_players_on_map(client);
        }
    }
}

void Game::advance_clock() {
    if (clock.tick()) {
        broadcast(ServerMessage(ClockDTO(static_cast<uint16_t>(clock.day()),
                                         static_cast<uint16_t>(clock.minutes_of_day()))),
                  [](const Player&) { return true; });
    }
}
