#ifndef CLIENT_GAME_INVENTORY_H_
#define CLIENT_GAME_INVENTORY_H_

#include <vector>

#include "common/protocol/game/server_to_client/server_msg.h"

/*
    Inventario del jugador local y slot elegido.
*/
class Inventory {
public:
    enum class Icon { NONE, AXE, PICKAXE, SHOVEL, SWORD, BASKET, WATERING_CAN, COUNT };

    struct Slot {
        Icon icon = Icon::NONE;
        int amount = 0;
    };

    static constexpr int HOTBAR_SLOTS = 9;

private:
    std::vector<Slot> all_slots;
    int selected;

    static Slot to_slot(const SlotInfo& slot);

public:
    Inventory();

    void update(const InventoryDTO& inventory);
    void select(int slot);
    int selected_slot() const;
    Slot slot(int index) const;
};

#endif  // CLIENT_GAME_INVENTORY_H_
