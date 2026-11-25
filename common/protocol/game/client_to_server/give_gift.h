#ifndef __GIVE_GIFT_H__
#define __GIVE_GIFT_H__

#include <cstdint>

#include "common/protocol/game/game_operations.h"

struct GiveGiftDTO {
    ClientOp::SlotIDX slot_idx;
    uint16_t amount;
    EntityID entity;

    GiveGiftDTO(const ClientOp::SlotIDX& slot_idx, const uint16_t& amount, const EntityID& entity):
            slot_idx(slot_idx), amount(amount), entity(entity) {}
};

#endif  // __GAME_GIFT_H__
