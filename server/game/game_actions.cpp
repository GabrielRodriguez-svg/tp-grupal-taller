#include <cmath>
#include <cstdint>
#include <functional>
#include <string>
#include <utility>
#include <vector>

#include "common/map/tile_info.h"
#include "common/protocol/game/direction.h"
#include "common/protocol/game/game_operations.h"
#include "common/protocol/game/server_to_client/action_result.h"
#include "common/protocol/game/server_to_client/chest_content.h"
#include "common/protocol/game/server_to_client/inventory_dto.h"
#include "common/protocol/game/server_to_client/self_stats.h"
#include "common/protocol/game/server_to_client/server_msg.h"
#include "common/protocol/game/server_to_client/tiles_changed.h"
#include "common/protocol/inventory/item_type.h"
#include "common/protocol/inventory/quality.h"
#include "entity/player/vitals.h"
#include "entity/position.h"
#include "server/game/action_result_game.h"
#include "server/game/client_message_handler.h"
#include "server/game/entity/collision_checker.h"
#include "server/game/entity/player/player.h"
#include "server/game/inventory/chest.h"
#include "server/game/inventory/inventory.h"
#include "server/game/inventory/inventory_status.h"
#include "server/game/inventory/item/product/product.h"
#include "server/game/map/tile_position.h"
#include "server/game/map/zone_location.h"
#include "server/game/world_events.h"

#include "game.h"

namespace {

ActionResult to_action_result(ActionResultGame result) {
    switch (result) {
        case ActionResultGame::OK:
            return ActionResult::INVALID_TARGET;
        case ActionResultGame::NOT_ALLOWED_HERE:
            return ActionResult::NOT_ALLOWED_HERE;
        case ActionResultGame::INVALID_TARGET:
            return ActionResult::INVALID_TARGET;
        case ActionResultGame::NOT_READY:
            return ActionResult::NOT_READY;
        case ActionResultGame::NOT_ENOUGH_ENERGY:
            return ActionResult::NOT_ENOUGHT_ENERGY;
        case ActionResultGame::INVENTORY_FULL:
            return ActionResult::INVENTORY_FULL;
    }
    return ActionResult::INVALID_TARGET;
}


bool is_in_player_range(const Player& player, const TilePosition& position) {
    const auto dx = player.get_position().get_x() -
                    (static_cast<float>(position.get_x()) + TILE_CENTER_OFFSET);
    const auto dy = player.get_position().get_y() -
                    (static_cast<float>(position.get_y()) + TILE_CENTER_OFFSET);
    return std::hypot(dx, dy) <= PLAYER_INTERACTION_RANGE;
}

}  // namespace

/* COMMANDS TO PROCESS  */

void Game::move(const std::string& name, const Direction& direction) {
    const auto& it = players.find(name);
    if (it != players.end()) {
        auto& player = it->second.second;
        player.set_direction(direction);
    }
}

void Game::use_item(const std::string& name, const uint8_t slot_idx, const uint16_t x_tile_pos,
                    const uint16_t y_tile_pos) {

    const auto& it = players.find(name);
    if (it != players.end()) {
        auto tile_pos = TilePosition(x_tile_pos, y_tile_pos);
        auto& player = it->second.second;

        /* Si está fuera del rango de uso del jugador, no se utiliza*/
        const TilePosition position(x_tile_pos, y_tile_pos);
        if (!is_in_player_range(player, position)) {
            send_to(name, ServerMessage(ActionResultDTO(ClientOp::GameOperations::USE_ITEM,
                                                        ActionResult::TOO_FAR)));
            return;
        }

        auto res = it->second.second.use_item(slot_idx, tile_pos, world);
        if (res != ActionResultGame::OK) {
            send_to(name, ServerMessage(ActionResultDTO(ClientOp::GameOperations::USE_ITEM,
                                                        to_action_result(res))));
        } else {
            auto& vitals = player.get_vitals();
            send_to(name, ServerMessage(SelfStatsDTO(vitals.get_life(), vitals.get_max_life(),
                                                     vitals.get_energy(), vitals.get_max_energy(),
                                                     player.get_actual_coins())));
            send_to(name, ServerMessage(InventoryDTO(player.inventory_slots())));
            for (auto& changed: world.take_tile_change_events()) {
                const auto location = changed.location;
                std::vector<TileRuntimeInfo> changed_tiles;
                changed_tiles.push_back(std::move(changed.tile));
                broadcast(ServerMessage(TilesChangedDTO(std::move(changed_tiles))),
                          [&location](const Player& other_player) {
                              return other_player.get_actual_location() == location;
                          });
            }
        }
    }
}

void Game::interact_tile(const std::string& name, const uint16_t x_tile_pos,
                         const uint16_t y_tile_pos) {
    const auto player_it = players.find(name);
    if (player_it == players.end()) {
        return;
    }

    auto& player = player_it->second.second;
    const TilePosition position(x_tile_pos, y_tile_pos);
    player.interact_entity(0);

    if (!is_in_player_range(player, position)) {
        send_to(name, ServerMessage(ActionResultDTO(ClientOp::GameOperations::INTERACT_TILE,
                                                    ActionResult::TOO_FAR)));
        return;
    }

    auto* chest = world.get_chest(player.get_actual_location(), position);
    if (chest == nullptr) {
        send_to(name, ServerMessage(ActionResultDTO(ClientOp::GameOperations::INTERACT_TILE,
                                                    ActionResult::INVALID_TARGET)));
        return;
    }
    send_to(name, ServerMessage(ChestContentDTO(x_tile_pos, y_tile_pos, chest->list_slots())));
}

void Game::interact_entity(const std::string& name, const EntityID entity_id) {
    const auto player_it = players.find(name);
    const auto entity_it = all_entities.find(entity_id);
    if (player_it == players.end() || entity_it == all_entities.end()) {
        send_to(name, ServerMessage(ActionResultDTO(ClientOp::GameOperations::INTERACT_ENTITY,
                                                    ActionResult::INVALID_TARGET)));
        return;
    }

    auto& player = player_it->second.second;
    const auto& target = *entity_it->second;

    if (target.get_id() == player.get_id() ||
        (target.get_kind() != EntityKind::PLAYER && target.get_kind() != EntityKind::NPC &&
         target.get_kind() != EntityKind::ANIMAL) ||
        target.get_location() != player.get_actual_location()) {
        send_to(name, ServerMessage(ActionResultDTO(ClientOp::GameOperations::INTERACT_ENTITY,
                                                    ActionResult::INVALID_TARGET)));
        return;
    }

    /* verificamos que la hitbox esté en el rango de interacción*/
    const auto target_hitbox = target.local_hitbox();
    const auto target_x = target_hitbox.x + target_hitbox.width * HITBOX_CENTER_FACTOR;
    const auto target_y = target_hitbox.y + target_hitbox.height * HITBOX_CENTER_FACTOR;

    if (std::hypot(player.get_position().get_x() - target_x,
                   player.get_position().get_y() - target_y) > PLAYER_INTERACTION_RANGE) {
        send_to(name, ServerMessage(ActionResultDTO(ClientOp::GameOperations::INTERACT_ENTITY,
                                                    ActionResult::TOO_FAR)));
        return;
    }

    // si es un animal, probamos si tiene producto para recolectar y si hay espacio en el inventario
    // del jugador
    if (target.get_kind() == EntityKind::ANIMAL) {
        const auto product_type = world.animal_product_type(entity_id);
        if (!product_type) {
            send_to(name, ServerMessage(ActionResultDTO(ClientOp::GameOperations::INTERACT_ENTITY,
                                                        ActionResult::NOT_READY)));
            return;
        }

        // si no entra en el inventario, no se puede recolectar
        const auto subtype = static_cast<uint8_t>(product_type.value());
        if (!player.can_put_in(ItemType::ANIMAL_PRODUCT, subtype, Quality::Base)) {
            send_to(name, ServerMessage(ActionResultDTO(ClientOp::GameOperations::INTERACT_ENTITY,
                                                        ActionResult::INVENTORY_FULL)));
            return;
        }

        // entra, entonces colectamos
        if (!world.collect_animal_product(entity_id)) {
            send_to(name, ServerMessage(ActionResultDTO(ClientOp::GameOperations::INTERACT_ENTITY,
                                                        ActionResult::INVALID_TARGET)));
            return;
        }

        if (player.add_item(std::make_unique<Product>(*product_type), ANIMAL_PRODUCT_BATCH_SIZE) !=
            InventoryResponse::OK) {
            send_to(name, ServerMessage(ActionResultDTO(ClientOp::GameOperations::INTERACT_ENTITY,
                                                        ActionResult::INVENTORY_FULL)));
            return;
        }
        // dejamos marcado la última entidad con la que interactuó el jugador
        player.interact_entity(entity_id);
        send_to(name, ServerMessage(InventoryDTO(player.inventory_slots())));
        return;
    }
    player.interact_entity(entity_id);
}

void Game::swap_slots(const std::string& name, const uint8_t slot_idx_1, const uint8_t slot_idx_2) {
    const auto& it = players.find(name);
    if (it != players.end()) {
        auto res = it->second.second.swap_slots(slot_idx_1, slot_idx_2);
        if (res == InventoryResponse::OK) {
            send_to(name, ServerMessage(InventoryDTO(it->second.second.inventory_slots())));
        } else {
            send_to(name, ServerMessage(ActionResultDTO(ClientOp::GameOperations::SWAP_SLOTS,
                                                        ActionResult::INVALID_SLOT)));
        }
    }
}

void Game::chest_transfer(const std::string& name, const uint16_t x_tile_pos,
                          const uint16_t y_tile_pos, const bool is_from_chest,
                          const uint8_t slot_idx, const uint8_t amount) {
    const auto player_it = players.find(name);
    if (player_it == players.end()) {
        return;
    }

    auto& player = player_it->second.second;
    const TilePosition position(x_tile_pos, y_tile_pos);

    const auto dx =
            player.get_position().get_x() - (static_cast<float>(x_tile_pos) + TILE_CENTER_OFFSET);
    const auto dy =
            player.get_position().get_y() - (static_cast<float>(y_tile_pos) + TILE_CENTER_OFFSET);
    if (std::hypot(dx, dy) > PLAYER_INTERACTION_RANGE) {
        send_to(name, ServerMessage(ActionResultDTO(ClientOp::GameOperations::CHEST_TRANSFER,
                                                    ActionResult::TOO_FAR)));
        return;
    }
    auto* chest = world.get_chest(player.get_actual_location(), position);
    if (chest == nullptr || amount == 0) {
        send_to(name, ServerMessage(ActionResultDTO(ClientOp::GameOperations::CHEST_TRANSFER,
                                                    ActionResult::INVALID_TARGET)));
        return;
    }
    if (slot_idx >= (is_from_chest ? CHEST_SIZE : DEFAULT_PLAYER_INVENTORY_SIZE)) {
        send_to(name, ServerMessage(ActionResultDTO(ClientOp::GameOperations::CHEST_TRANSFER,
                                                    ActionResult::INVALID_SLOT)));
        return;
    }

    bool transferred = false;
    bool inventory_full = false;
    if (is_from_chest) {
        auto item = chest->take_out_item(slot_idx, amount);
        if (item.first != nullptr) {
            if (player.add_item(std::move(item.first), item.second) == InventoryResponse::OK) {
                transferred = true;
            } else {
                inventory_full = true;
                chest->put_inside_item(std::move(item.first), slot_idx, item.second);
            }
        }
    } else {
        auto item = player.take_out_item(slot_idx, amount);
        if (item.first != nullptr) {
            if (chest->put_inside_item(std::move(item.first), item.second)) {
                transferred = true;
            } else {
                inventory_full = true;
                player.add_item_at_index(std::move(item.first), slot_idx, item.second);
            }
        }
    }

    if (!transferred) {
        send_to(name,
                ServerMessage(ActionResultDTO(ClientOp::GameOperations::CHEST_TRANSFER,
                                              inventory_full ? ActionResult::INVENTORY_FULL :
                                                               ActionResult::INVALID_TARGET)));
        return;
    }
    send_to(name, ServerMessage(InventoryDTO(player.inventory_slots())));
    send_to(name, ServerMessage(ChestContentDTO(x_tile_pos, y_tile_pos, chest->list_slots())));
}
