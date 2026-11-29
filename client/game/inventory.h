#ifndef CLIENT_GAME_INVENTORY_H_
#define CLIENT_GAME_INVENTORY_H_

#include <vector>

#include "common/protocol/game/server_to_client/server_msg.h"

/*
    Inventario del jugador local y slot elegido.
*/
class Inventory {
public:
    static constexpr int HOTBAR_SLOTS = 9;

private:
    std::vector<SlotInfo> all_slots;
    int selected;

public:
    Inventory();

    void update(const InventoryDTO& inventory);
    void select(int slot);
    int selected_slot() const;
    SlotInfo slot(int index) const;
    int slot_count() const;
};

#endif  // CLIENT_GAME_INVENTORY_H_
