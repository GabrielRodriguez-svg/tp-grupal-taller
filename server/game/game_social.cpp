#include <algorithm>
#include <array>
#include <cmath>
#include <cstdint>
#include <functional>
#include <limits>
#include <map>
#include <memory>
#include <optional>
#include <stdexcept>
#include <string>
#include <utility>

#include "common/constants.h"
#include "common/entity/entity_kind.h"
#include "common/entity/entity_removed_reason.h"
#include "common/map/zone_type.h"
#include "common/protocol/game/client_to_server/kind.h"
#include "common/protocol/game/game_operations.h"
#include "common/protocol/game/server_to_client/action_result.h"
#include "common/protocol/game/server_to_client/center_state.h"
#include "common/protocol/game/server_to_client/chat_message.h"
#include "common/protocol/game/server_to_client/entity_removed.h"
#include "common/protocol/game/server_to_client/game_completed.h"
#include "common/protocol/game/server_to_client/gift_offer.h"
#include "common/protocol/game/server_to_client/gift_result.h"
#include "common/protocol/game/server_to_client/inventory_dto.h"
#include "common/protocol/game/server_to_client/multiplayer_code.h"
#include "common/protocol/game/server_to_client/server_msg.h"
#include "common/protocol/inventory/item_info.h"
#include "common/protocol/inventory/item_type.h"
#include "common/protocol/inventory/quality.h"
#include "common/queue.h"
#include "server/game/client_message_handler.h"
#include "server/game/code_generator.h"
#include "server/game/entity/collision_checker.h"
#include "server/game/entity/npc/npc.h"
#include "server/game/entity/player/player.h"
#include "server/game/inventory/item/product/product.h"
#include "server/game/inventory/item/seed/seed.h"
#include "server/game/map/zone_location.h"
#include "server/game/market/market_chat.h"
#include "server/game/market/market_command.h"
#include "server/game/market/merchant_names.h"

#include "game.h"

namespace {

bool inventories_equal(const std::vector<SlotInfo>& left, const std::vector<SlotInfo>& right) {
    return left.size() == right.size() &&
           std::equal(left.begin(), left.end(), right.begin(),
                      [](const SlotInfo& first, const SlotInfo& second) {
                          return first.info.item_type == second.info.item_type &&
                                 first.info.subtype == second.info.subtype &&
                                 first.info.quality == second.info.quality &&
                                 first.amount == second.amount;
                      });
}

}  // namespace

void Game::send_chat(const std::string& player_name, const std::string& text,
                     const KindMessage& kind, const std::optional<std::string>& recipient) {
    if (kind == KindMessage::NPC_COMMAND) {
        send_npc_command(player_name, text, recipient);
        return;
    }

    auto chat_message = ServerMessage(ChatMessageDTO(kind, player_name, text));

    if (recipient.has_value()) {
        // si hay destinatario, le mandamos el mensaje solo a él
        send_to(recipient.value(), std::move(chat_message));
    } else if (kind == KindMessage::CHEAT) {
        // si es de tipo cheat, debemos procesarlo y devolver el resultado
        // to do; procesar el cheat y devolver el resultado

    } else if (kind == KindMessage::SYSTEM) {
        // éste caso nunca debería llegar al server, ya que system solo manda el server
        // en éste caso por más que llegue no hacemos nada.
        // do nothing
    } else {
        // si no hay destinatario, le mandamos el mensaje a todos los jugadores
        broadcast(chat_message, [](const Player&) { return true; });
    }
}

void Game::send_npc_command(const std::string& player_name, const std::string& text,
                            const std::optional<std::string>& merchant_name) {
    const auto player_it = players.find(player_name);
    if (player_it == players.end() || !player_it->second.second.connected()) {
        return;
    }

    const auto merchant = merchant_from_name(merchant_name.value_or(""));
    auto answer = std::string("No sé con quién estás hablando.");

    if (merchant.has_value()) {
        auto& player = player_it->second.second;
        const auto player_location = player.get_actual_location();

        const auto nearby_merchant = std::any_of(
                all_entities.begin(), all_entities.end(),
                [&player, &player_location, &merchant](const auto& entry) {
                    const auto* npc = dynamic_cast<const Npc*>(entry.second);
                    if (npc == nullptr || npc->get_location() != player_location ||
                        npc->get_subtype() != static_cast<uint8_t>(*merchant)) {
                        return false;
                    }

                    const auto dx = player.get_position().get_x() - npc->get_position().get_x();
                    const auto dy = player.get_position().get_y() - npc->get_position().get_y();

                    return std::hypot(dx, dy) <= PLAYER_INTERACTION_RANGE;
                });

        if (nearby_merchant) {
            const auto previous_inventory = player.inventory_slots();
            const auto previous_coins = player.get_actual_coins();

            const auto command = parse_market_command(text);

            if (*merchant == NpcType::MARNIE && command.kind == MarketCommandKind::BUY) {
                const auto result = market.buy_animal(*merchant, command.product, command.amount,
                                                      player.get_wallet(), world);

                switch (result) {
                    case TransactionResult::OK:
                        answer = "Compraste " + std::to_string(command.amount) + " " +
                                 command.product + ".";
                        break;

                    case TransactionResult::NOT_ENOUGH_MONEY:
                        answer = "No te alcanza para comprar este animal.";
                        break;

                    case TransactionResult::NOT_OFFERED:
                        answer = "Marnie sólo vende vacas y gallinas.";
                        break;

                    case TransactionResult::FARM_FULL:
                        answer = "No hay espacio disponible o se alcanzó el límite de animales.";
                        break;

                    case TransactionResult::UNKNOWN_PRODUCT:
                    case TransactionResult::INVENTORY_FULL:
                    case TransactionResult::NOT_ENOUGH_ITEMS:
                        answer = "No se pudo completar la compra.";
                        break;
                }
            } else {
                answer = run_market_command(market, *merchant, text, player.get_wallet(),
                                            player.get_inventory(),
                                            static_cast<uint16_t>(clock.day()));
            }

            auto current_inventory = player.inventory_slots();

            if (!inventories_equal(previous_inventory, current_inventory)) {
                send_to(player_name, ServerMessage(InventoryDTO(std::move(current_inventory))));
            }

            if (previous_coins != player.get_actual_coins()) {
                send_self_stats(player_name);
            }
        } else {
            answer = "No estás cerca de ese comerciante.";
        }
    }

    const auto sender = merchant_name.value_or("npc");

    try {
        player_it->second.first->push(
                ServerMessage(ChatMessageDTO(KindMessage::NPC_COMMAND, sender, answer)));
    } catch (const ClosedQueue&) {
        disconnect(player_name);
    }
}

void Game::give_gift(const std::string& name, const GiveGiftDTO& gift) {
    const auto sender_it = players.find(name);
    if (sender_it == players.end() || !sender_it->second.second.connected()) {
        return;
    }

    const auto recipient_it = std::find_if(
            players.begin(), players.end(),
            [&gift](const auto& entry) { return entry.second.second.get_id() == gift.entity; });
    if (recipient_it == players.end() || recipient_it->first == name ||
        !recipient_it->second.second.connected() ||
        recipient_it->second.second.get_actual_location() !=
                sender_it->second.second.get_actual_location()) {
        send_to(name, ServerMessage(ActionResultDTO(ClientOp::GameOperations::GIVE_GIFT,
                                                    ActionResult::INVALID_TARGET)));
        return;
    }

    auto& sender = sender_it->second.second;
    auto& recipient = recipient_it->second.second;
    const auto dx = sender.get_position().get_x() - recipient.get_position().get_x();
    const auto dy = sender.get_position().get_y() - recipient.get_position().get_y();
    if (std::hypot(dx, dy) > PLAYER_INTERACTION_RANGE) {
        send_to(name, ServerMessage(ActionResultDTO(ClientOp::GameOperations::GIVE_GIFT,
                                                    ActionResult::TOO_FAR)));
        return;
    }

    const auto slots = sender.inventory_slots();
    if (gift.slot_idx >= slots.size()) {
        send_to(name, ServerMessage(ActionResultDTO(ClientOp::GameOperations::GIVE_GIFT,
                                                    ActionResult::INVALID_SLOT)));
        return;
    }
    const auto& slot = slots[gift.slot_idx];
    if (slot.amount == 0 || gift.amount == 0 || gift.amount > slot.amount) {
        send_to(name, ServerMessage(ActionResultDTO(ClientOp::GameOperations::GIVE_GIFT,
                                                    ActionResult::INVALID_TARGET)));
        return;
    }

    if (slot.info.item_type == static_cast<uint8_t>(ItemType::TOOL)) {
        send_to(name, ServerMessage(ActionResultDTO(ClientOp::GameOperations::GIVE_GIFT,
                                                    ActionResult::INVALID_TARGET)));
        return;
    }

    const auto first_id = next_gift_id;
    while (pending_gifts.contains(next_gift_id)) {
        next_gift_id = next_gift_id == UINT16_MAX ? 1 : static_cast<uint16_t>(next_gift_id + 1);
        if (next_gift_id == first_id) {
            send_to(name, ServerMessage(ActionResultDTO(ClientOp::GameOperations::GIVE_GIFT,
                                                        ActionResult::INVALID_TARGET)));
            return;
        }
    }

    const auto gift_id = next_gift_id;
    next_gift_id = next_gift_id == UINT16_MAX ? 1 : static_cast<uint16_t>(next_gift_id + 1);
    pending_gifts.emplace(gift_id, PendingGift{.sender = name,
                                               .recipient = recipient_it->first,
                                               .sender_slot = gift.slot_idx,
                                               .amount = gift.amount,
                                               .item = slot.info});
    send_to(recipient_it->first,
            ServerMessage(GiftOfferDTO(
                    gift_id, name,
                    SlotInfo{.info = slot.info, .amount = static_cast<uint8_t>(gift.amount)})));
}

void Game::answer_gift(const std::string& name, const AnswerGiftDTO& answer) {
    const auto gift_it = pending_gifts.find(answer.gift_id);
    if (gift_it == pending_gifts.end() || gift_it->second.recipient != name) {
        send_to(name, ServerMessage(ActionResultDTO(ClientOp::GameOperations::ANSWER_GIFT,
                                                    ActionResult::INVALID_TARGET)));
        return;
    }
    if (answer.answer != AnswerType::ACCEPT && answer.answer != AnswerType::REFUSE) {
        send_to(name, ServerMessage(ActionResultDTO(ClientOp::GameOperations::ANSWER_GIFT,
                                                    ActionResult::INVALID_TARGET)));
        return;
    }

    const auto gift = gift_it->second;
    if (answer.answer == AnswerType::REFUSE) {
        const ServerMessage result(GiftResultDTO(answer.gift_id, GiftResult::REFUSED));
        send_to(gift.sender, ServerMessage(result));
        send_to(gift.recipient, ServerMessage(result));
        pending_gifts.erase(gift_it);
        return;
    }

    const auto sender_it = players.find(gift.sender);
    const auto recipient_it = players.find(gift.recipient);
    if (sender_it == players.end() || recipient_it == players.end() ||
        !recipient_it->second.second.connected()) {
        send_to(name, ServerMessage(GiftResultDTO(answer.gift_id, GiftResult::EXPIRED)));
        pending_gifts.erase(gift_it);
        return;
    }

    auto& sender = sender_it->second.second;
    auto& recipient = recipient_it->second.second;
    if (sender.get_actual_location() != recipient.get_actual_location()) {
        send_to(name, ServerMessage(ActionResultDTO(ClientOp::GameOperations::ANSWER_GIFT,
                                                    ActionResult::TOO_FAR)));
        return;
    }
    const auto dx = sender.get_position().get_x() - recipient.get_position().get_x();
    const auto dy = sender.get_position().get_y() - recipient.get_position().get_y();
    if (std::hypot(dx, dy) > PLAYER_INTERACTION_RANGE) {
        send_to(name, ServerMessage(ActionResultDTO(ClientOp::GameOperations::ANSWER_GIFT,
                                                    ActionResult::TOO_FAR)));
        return;
    }

    const auto slots = sender.inventory_slots();
    if (gift.sender_slot >= slots.size() ||
        slots[gift.sender_slot].info.item_type != gift.item.item_type ||
        slots[gift.sender_slot].info.subtype != gift.item.subtype ||
        slots[gift.sender_slot].info.quality != gift.item.quality ||
        slots[gift.sender_slot].amount < gift.amount) {
        const ServerMessage result(GiftResultDTO(answer.gift_id, GiftResult::EXPIRED));
        send_to(gift.sender, ServerMessage(result));
        send_to(gift.recipient, ServerMessage(result));
        pending_gifts.erase(gift_it);
        return;
    }

    auto item = sender.take_out_item(gift.sender_slot, gift.amount);
    if (item.first == nullptr || item.second != gift.amount) {
        send_to(name, ServerMessage(ActionResultDTO(ClientOp::GameOperations::ANSWER_GIFT,
                                                    ActionResult::INVALID_TARGET)));
        return;
    }

    if (recipient.add_item(std::move(item.first), item.second) != InventoryResponse::OK) {
        if (sender.add_item_at_index(std::move(item.first), gift.sender_slot, item.second) !=
            InventoryResponse::OK) {
            throw std::logic_error("failed to restore a gift rejected by the recipient inventory");
        }
        send_to(name, ServerMessage(ActionResultDTO(ClientOp::GameOperations::ANSWER_GIFT,
                                                    ActionResult::INVENTORY_FULL)));
        return;
    }

    send_to(gift.sender, ServerMessage(InventoryDTO(sender.inventory_slots())));
    send_to(gift.recipient, ServerMessage(InventoryDTO(recipient.inventory_slots())));
    const ServerMessage result(GiftResultDTO(answer.gift_id, GiftResult::ACCEPTED));
    send_to(gift.sender, ServerMessage(result));
    send_to(gift.recipient, ServerMessage(result));
    pending_gifts.erase(gift_it);
}

void Game::broadcast_center_state() {
    const ServerMessage state(CenterStateDTO(community_center.state()));
    broadcast(state, [](const Player&) { return true; });
}

void Game::complete_center_set(SetType set) {
    broadcast_center_state();
    const auto credit_coins = [this](Player& player, uint32_t amount) {
        while (amount > 0) {
            const auto part = static_cast<uint16_t>(
                    std::min<uint32_t>(amount, std::numeric_limits<uint16_t>::max()));
            player.add_coins(part);
            amount -= part;
        }
    };

    switch (set) {
        case SetType::CROP_SET: {
            constexpr std::array rewards{
                    std::pair{SeedType::STRAWBERRY, COMMUNITY_CENTER_CROP_SEED_REWARD},
                    std::pair{SeedType::GREEN_ONION, COMMUNITY_CENTER_CROP_SEED_REWARD},
                    std::pair{SeedType::POTATO, COMMUNITY_CENTER_CROP_SEED_REWARD},
                    std::pair{SeedType::PUMPKIN, COMMUNITY_CENTER_CROP_SEED_REWARD}};
            for (const auto& [_, client]: players) {
                auto& pending = pending_seed_rewards[client.second.get_id()];
                for (const auto& [type, amount]: rewards) {
                    pending.push_back(PendingSeedReward{.type = type, .amount = amount});
                }
            }
            retry_pending_seed_rewards();
            break;
        }
        case SetType::METALS_SET:
            for (auto& [name, client]: players) {
                credit_coins(client.second, COMMUNITY_CENTER_METALS_COIN_REWARD);
                if (client.second.connected()) {
                    send_self_stats(name);
                }
            }
            break;
        case SetType::ANIMAL_SET: {
            const auto cows_added = world.add_animals(AnimalType::COW, COMMUNITY_CENTER_COW_REWARD);
            const auto chickens_added =
                    world.add_animals(AnimalType::CHICKEN, COMMUNITY_CENTER_CHICKEN_REWARD);
            const auto compensation =
                    static_cast<uint32_t>(COMMUNITY_CENTER_COW_REWARD - cows_added) *
                            configuration.prices_config.get_price_of_animal(AnimalType::COW).price +
                    static_cast<uint32_t>(COMMUNITY_CENTER_CHICKEN_REWARD - chickens_added) *
                            configuration.prices_config.get_price_of_animal(AnimalType::CHICKEN)
                                    .price;
            if (compensation > 0) {
                for (auto& [name, client]: players) {
                    credit_coins(client.second, compensation);
                    if (client.second.connected()) {
                        send_self_stats(name);
                    }
                }
            }
            break;
        }
        case SetType::FIGHT_SET:
            for (auto& [name, client]: players) {
                client.second.increase_vitals_by_quarter();
                if (client.second.connected()) {
                    send_self_stats(name);
                }
            }
            break;
        case SetType::MONEY_SET:
            market.schedule_money_set_reward();
            break;
    }

    if (community_center.all_sets_completed()) {
        broadcast(ServerMessage(GameCompletedDTO()), [](const Player&) { return true; });
    }
}

void Game::retry_pending_seed_rewards() {
    for (auto reward = pending_seed_rewards.begin(); reward != pending_seed_rewards.end();) {
        const auto player_it =
                std::find_if(players.begin(), players.end(), [&reward](const auto& entry) {
                    return entry.second.second.get_id() == reward->first;
                });
        if (player_it == players.end()) {
            reward = pending_seed_rewards.erase(reward);
            continue;
        }

        auto& player = player_it->second.second;
        bool inventory_changed = false;
        auto& pending = reward->second;
        for (auto item = pending.begin(); item != pending.end();) {
            if (player.add_item(std::make_unique<Seed>(item->type), item->amount) ==
                InventoryResponse::OK) {
                inventory_changed = true;
                item = pending.erase(item);
            } else {
                ++item;
            }
        }
        if (inventory_changed && player.connected()) {
            send_to(player_it->first, ServerMessage(InventoryDTO(player.inventory_slots())));
        }
        if (pending.empty()) {
            reward = pending_seed_rewards.erase(reward);
        } else {
            ++reward;
        }
    }
}

void Game::donate_item(const std::string& name, const uint8_t slot_idx, const uint8_t amount) {
    const auto player_it = players.find(name);
    if (player_it == players.end() || !player_it->second.second.connected()) {
        return;
    }

    auto& player = player_it->second.second;
    if (player.get_actual_location().zone != ZoneType::COMUNITY_CENTER) {
        send_to(name, ServerMessage(ActionResultDTO(ClientOp::GameOperations::DONATE_ITEM,
                                                    ActionResult::NOT_ALLOWED_HERE)));
        return;
    }

    const auto slots = player.inventory_slots();
    if (slot_idx >= slots.size()) {
        send_to(name, ServerMessage(ActionResultDTO(ClientOp::GameOperations::DONATE_ITEM,
                                                    ActionResult::INVALID_SLOT)));
        return;
    }
    if (amount == 0 || amount > slots[slot_idx].amount) {
        send_to(name, ServerMessage(ActionResultDTO(ClientOp::GameOperations::DONATE_ITEM,
                                                    ActionResult::INVALID_TARGET)));
        return;
    }

    const auto donation = community_center.quote_item_donation(slots[slot_idx].info, amount);
    if (!donation) {
        send_to(name, ServerMessage(ActionResultDTO(ClientOp::GameOperations::DONATE_ITEM,
                                                    ActionResult::INVALID_TARGET)));
        return;
    }

    const auto was_complete = community_center.is_complete(donation->set);
    auto item = player.take_out_item(slot_idx, donation->amount);
    if (!item.first || item.second != donation->amount ||
        !community_center.record_item_donation(slots[slot_idx].info, donation->amount)) {
        if (item.first && player.add_item_at_index(std::move(item.first), slot_idx, item.second) !=
                                  InventoryResponse::OK) {
            throw std::logic_error("failed to restore an item after a rejected donation");
        }
        send_to(name, ServerMessage(ActionResultDTO(ClientOp::GameOperations::DONATE_ITEM,
                                                    ActionResult::INVALID_TARGET)));
        return;
    }

    send_to(name, ServerMessage(InventoryDTO(player.inventory_slots())));
    if (!was_complete && community_center.is_complete(donation->set)) {
        complete_center_set(donation->set);
    }
}

void Game::donate_coins(const std::string& name, const uint32_t amount) {
    const auto player_it = players.find(name);
    if (player_it == players.end() || !player_it->second.second.connected()) {
        return;
    }

    auto& player = player_it->second.second;
    if (player.get_actual_location().zone != ZoneType::COMUNITY_CENTER) {
        send_to(name, ServerMessage(ActionResultDTO(ClientOp::GameOperations::DONATE_COINS,
                                                    ActionResult::NOT_ALLOWED_HERE)));
        return;
    }

    const auto accepted_amount = std::min(
            {amount, community_center.remaining_coin_donation(), player.get_actual_coins()});
    if (accepted_amount == 0) {
        send_to(name, ServerMessage(ActionResultDTO(ClientOp::GameOperations::DONATE_COINS,
                                                    player.get_actual_coins() == 0 ?
                                                            ActionResult::NOT_ENOUGHT_COINS :
                                                            ActionResult::INVALID_TARGET)));
        return;
    }

    const auto donation = static_cast<uint16_t>(accepted_amount);
    const auto was_complete = community_center.is_complete(SetType::MONEY_SET);
    if (!player.spend_coins(donation)) {
        send_to(name, ServerMessage(ActionResultDTO(ClientOp::GameOperations::DONATE_COINS,
                                                    ActionResult::NOT_ENOUGHT_COINS)));
        return;
    }
    if (!community_center.record_coin_donation(donation)) {
        player.add_coins(donation);
        send_to(name, ServerMessage(ActionResultDTO(ClientOp::GameOperations::DONATE_COINS,
                                                    ActionResult::INVALID_TARGET)));
        return;
    }

    send_self_stats(name);
    if (!was_complete && community_center.is_complete(SetType::MONEY_SET)) {
        complete_center_set(SetType::MONEY_SET);
    }
}

void Game::world_map(const std::string& name, const bool subscribe) {
    const auto& it = players.find(name);
    if (it != players.end()) {
        // en base a si está suscripto o no, el snapshot sabe a qué jugador mandarle la posición
        // de todos los jugadores en el world map, si no está suscripto, ya deja de mandarsele.
        try {
            if (subscribe) {
                it->second.second.subscribe();
            } else {
                it->second.second.unsubscribe();
            }
        } catch (const ClosedQueue&) {
            disconnect(name);
        }
    }
}

void Game::multiplayer_code(const std::string& name) {
    if (!code.has_value()) {
        code = code_generator.generate();
    }

    const auto& it = players.find(name);
    if (it != players.end()) {
        try {
            if (name != creator_name) {
                it->second.first->push(ServerMessage(
                        ActionResultDTO(ClientOp::GameOperations::REQUEST_MULTIPLAYER_CODE,
                                        ActionResult::NOT_ALLOWED_HERE)));
            } else {
                it->second.first->push(ServerMessage(ServerOp::MultiplayerCodeDTO(code.value())));
            }
        } catch (const ClosedQueue&) {
            disconnect(name);
        }
    }
}

void Game::disconnect(const std::string& name) {
    const auto& it = players.find(name);

    if (it != players.end()) {
        auto& player = it->second.second;
        auto& queue = it->second.first;

        if (!player.connected()) {
            return;
        }

        player.disconnect();
        queue.reset();

        broadcast(
                ServerMessage(EntityRemovedDTO(player.get_id(), EntityRemovedReason::DISCONNECTED)),
                [&player](const Player& other_player) {
                    return other_player.get_actual_location() == player.get_actual_location();
                });

        all_entities.erase(player.get_id());
        const auto location = player.get_actual_location();
        if (location.zone == ZoneType::DUNGEON &&
            std::none_of(players.begin(), players.end(), [&name, &location](const auto& entry) {
                return entry.first != name && entry.second.second.connected() &&
                       entry.second.second.get_actual_location() == location;
            })) {
            remove_dungeon_entities_from_snapshot(location);
            world.reset_dungeon_room(location.subzone);
        }

        broadcast(ServerMessage(ChatMessageDTO(KindMessage::SYSTEM, "SERVER",
                                               name + " se ha desconectado.")),
                  [](const Player&) { return true; });

        day_cycle.untrack_player(name);

        if (clock.is_day_ended() && day_cycle.tracked_count() > 0) {
            broadcast(ServerMessage(
                              DayOkProgressDTO(static_cast<uint8_t>(day_cycle.ok_count()),
                                               static_cast<uint8_t>(day_cycle.tracked_count()))),
                      [](const Player&) { return true; });
            if (day_cycle.all_ok()) {
                start_next_day();
            }
        }
    }
}
