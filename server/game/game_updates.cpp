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

    std::map<EntityID, ZoneLocation> previous_world_entities;
    for (const auto& [id, entity]: world.get_entities()) {
        previous_world_entities.emplace(id, entity->get_location());
    }

    world.update(collision_checker, active_players);

    for (const auto& event: world.take_events()) {
        if (const auto* changed = std::get_if<TileChangedEvent>(&event)) {
            std::vector<TileRuntimeInfo> changed_tiles{changed->tile};
            const auto location = changed->location;
            broadcast(ServerMessage(TilesChangedDTO(std::move(changed_tiles))),
                      [&location](const Player& player) {
                          return player.get_actual_location() == location;
                      });
        } else if (const auto* removed = std::get_if<EntityRemovedEvent>(&event)) {
            all_entities.erase(removed->id);
            const auto location = removed->location;
            broadcast(ServerMessage(EntityRemovedDTO(removed->id, removed->reason)),
                      [&location](const Player& player) {
                          return player.get_actual_location() == location;
                      });
        } else if (const auto* trap = std::get_if<TrapActivatedEvent>(&event)) {
            for (auto* player: active_players) {
                if (player->get_actual_location() == trap->location &&
                    trap->area.intersects(player->local_hitbox())) {
                    player->take_damage(trap->damage);
                    send_self_stats(player->get_name());
                }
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

    for (const auto& [id, location]: previous_world_entities) {
        if (world.get_entities().contains(id)) {
            continue;
        }
        all_entities.erase(id);
        broadcast(ServerMessage(EntityRemovedDTO(id, EntityRemovedReason::DIED)),
                  [&location](const Player& player) {
                      return player.get_actual_location() == location;
                  });
    }

    for (const auto& [_, entity]: all_entities) {
        if (entity->get_kind() != EntityKind::PLAYER && entity->get_kind() != EntityKind::ENEMY &&
            entity->get_kind() != EntityKind::PROJECTILE) {
            entity->update(collision_checker);
        }
    }
    retry_pending_seed_rewards();
}

void Game::update_players() {
    for (auto& [player_name, client]: players) {
        auto& player = client.second;

        if (!player.connected()) {
            continue;
        }
        player.update(collision_checker);
    }
}

void Game::process_commands() {
    ClientMessage msg;

    while (receiver->try_pop(msg)) {
        const auto& player_name = msg.player;

        // procesar el mensaje de éste jugador
        const auto& it = players.find(player_name);
        if (it != players.end()) {
            // auto& queue = it->second.first;
            auto& player = it->second.second;

            if (!player.connected()) {
                continue;  // si no está conectado, no procesamos el mensaje
            }

            /* Procesamod el mensaje de éste jugador */
            ClientMessageHandler handler(*this, player_name);
            std::visit(handler, msg.message);
        }
    }
}

void Game::notify_players() {
    for (auto& [player_name, client]: players) {
        auto& player = client.second;
        if (!player.connected()) {
            continue;
        }

        auto& location = player.get_actual_location();
        auto tile_position = player.get_tile_position();

        // si justo en esa posición del tile de ese jugador, hay un trigger, lo transportamos
        // y le avisamos a todos los jugadores de la zona en la que se fue y en la zona donde va
        // que la entidad se fue de uno y la entidad se unió del otro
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
