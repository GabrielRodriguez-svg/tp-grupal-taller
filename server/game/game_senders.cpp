#include <string>
#include <utility>
#include <vector>

#include "common/entity/entity_info.h"
#include "common/entity/entity_kind.h"
#include "common/protocol/game/server_to_client/center_state.h"
#include "common/protocol/game/server_to_client/clock.h"
#include "common/protocol/game/server_to_client/entity_added.h"
#include "common/protocol/game/server_to_client/inventory_dto.h"
#include "common/protocol/game/server_to_client/players_on_map.h"
#include "common/protocol/game/server_to_client/self_stats.h"
#include "common/protocol/game/server_to_client/server_msg.h"
#include "common/protocol/game/server_to_client/snapshot.h"
#include "common/protocol/game/server_to_client/welcome.h"
#include "common/protocol/game/server_to_client/world_map.h"
#include "common/protocol/game/server_to_client/zone_state.h"
#include "common/queue.h"
#include "entity/player/vitals.h"
#include "entity/position.h"
#include "server/game/client_message_handler.h"
#include "server/game/entity/collision_checker.h"
#include "server/game/entity/player/player.h"
#include "server/game/map/zone_location.h"

#include "game.h"

/* SENDERS */

void Game::send_welcome(const Player& player, ClientQueue queue) {
    queue->push(ServerMessage(WelcomeDTO(player.get_id())));
}

void Game::send_zone_info(const ZoneLocation& location, ClientQueue queue) {
    auto layers = world.get_static_zone(location.zone, location.subzone);
    auto& zone_dimensions = world.get_zone_dimensions(location.zone);
    auto info_zone = ZoneInfoDTO(location.zone, location.subzone, zone_dimensions.get_width(),
                                 zone_dimensions.get_height(), std::move(layers));
    queue->push(ServerMessage(std::move(info_zone)));
}

void Game::send_zone_state(const ZoneLocation& location, ClientQueue queue) {
    auto info_run_tiles = world.get_runtime_zone(location.zone, location.subzone);
    auto info_state = ZoneStateDTO(std::move(info_run_tiles));

    queue->push(ServerMessage(std::move(info_state)));
}

AllEntityInfo Game::make_entity_info(const Entity& entity) {
    const auto* player = dynamic_cast<const Player*>(&entity);
    if (player != nullptr) {
        return AllEntityInfo(entity.get_id(), entity.get_kind(), entity.get_subtype(),
                             entity.get_position().get_x(), entity.get_position().get_y(),
                             entity.get_direction(), entity.get_state(), entity.flags(),
                             get_player_info(player->get_name(), *player));
    }
    return AllEntityInfo(entity.get_id(), entity.get_kind(), entity.get_subtype(),
                         entity.get_position().get_x(), entity.get_position().get_y(),
                         entity.get_direction(), entity.get_state(), entity.flags());
}

void Game::broadcast_player_added(const Player& player) {
    const auto location = player.get_actual_location();
    const auto entity_id = player.get_id();
    auto entity_info = make_entity_info(player);
    broadcast(ServerMessage(EntityAddedDTO(std::move(entity_info))),
              [&location, entity_id](const Player& other_player) {
                  return other_player.get_id() != entity_id &&
                         other_player.get_actual_location() == location;
              });
}

void Game::send_entities_added(const ZoneLocation& location, ClientQueue client_queue) {
    for (const auto& [_, ptr_entity]: all_entities) {

        if (ptr_entity->get_location() == location) {
            auto entity_info = make_entity_info(*ptr_entity);
            client_queue->push(ServerMessage(EntityAddedDTO(std::move(entity_info))));
        }
    }
}

void Game::send_first_join(Player& player, ClientQueue queue) {
    const auto& actual_location = player.get_actual_location();
    send_welcome(player, queue);
    send_zone_info(actual_location, queue);
    send_zone_state(actual_location, queue);
    send_entities_added(actual_location, queue);
    send_self_stats(player.get_name());
    queue->push(ServerMessage(InventoryDTO(player.inventory_slots())));
    queue->push(ServerMessage(ClockDTO(static_cast<uint16_t>(clock.day()),
                                       static_cast<uint16_t>(clock.minutes_of_day()))));
    queue->push(ServerMessage(CenterStateDTO(community_center.state())));
    queue->push(ServerMessage(ServerOp::WorldMapDTO(world.get_world_map())));
}

void Game::send_players_on_map(const Client& client) {
    std::vector<PlayerOnMap> players_on_map{};

    for (const auto& [player_name, client_pair]: players) {
        const auto& player = client_pair.second;

        if (!player.connected()) {
            continue;  // si no está conectado no lo sumamos al mapa.
        }

        // tomamos todas las posiciones de todos los jugadores para que se mande al cliente que está
        // suscripto al world map
        players_on_map.emplace_back(player.get_id(), player_name, player.get_actual_location().zone,
                                    player.get_actual_location().subzone,
                                    player.get_position().get_x(), player.get_position().get_y());
    }
    client.first->push(ServerMessage(PlayersOnMapDTO(std::move(players_on_map))));
}

void Game::send_entities(const Client& client) {
    std::vector<BaseEntityInfo> entities_info{};

    for (const auto& [_, entity_ptr]: all_entities) {
        const auto& entity = *entity_ptr;
        if (!(entity.get_location() == client.second.get_actual_location())) {
            continue;
        }

        // como un jugador es una entidad y al desconectarse se elimina de la tabla de entidades
        // no hace falta verificar si es un player!

        entities_info.emplace_back(entity.get_id(), entity.get_position().get_x(),
                                   entity.get_position().get_y(), entity.get_direction(),
                                   entity.get_state(), entity.flags());
    }

    client.first->push(ServerMessage(SnapshotDTO(std::move(entities_info))));
}

void Game::send_self_stats(const std::string& player_name) {
    auto& client = players.at(player_name);
    const auto& vitals = client.second.get_vitals();

    client.first->push(ServerMessage(SelfStatsDTO(vitals.get_life(), vitals.get_max_life(),
                                                  vitals.get_energy(), vitals.get_max_energy(),
                                                  client.second.get_actual_coins())));
}

void Game::send_snapshots() {

    for (auto& [player_name, client]: players) {

        if (!client.second.connected()) {
            continue;  // si no está conectado, no le mandamos snapshot no verificamos
        }

        try {
            send_entities(client);
            if (client.second.subscribed_to_world_map()) {
                send_players_on_map(client);
            }


        } catch (const ClosedQueue&) {
            // si se ejecuta push en la cola de un cliente cerrado que todavia no fue removido, este
            // lanza closed queue y lo mas probable es que el cliente haya salido del juego/server
            // (y no que haya salido al lobby).
            disconnect(player_name);  // lo desconectamos
        }
    }
}
