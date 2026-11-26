#ifndef CLIENT_GAME_PLAYER_STATUS_H_
#define CLIENT_GAME_PLAYER_STATUS_H_

#include <array>

/*
    Datos del jugador que muestra el HUD (monedas, energia, hora e inventario).
*/
struct PlayerStatus {
    enum class Icon { NONE, AXE, PICKAXE, SHOVEL, SWORD, BASKET, WATERING_CAN, COUNT };

    struct Slot {
        Icon icon = Icon::NONE;
        int amount = 0;
    };

    static constexpr int SLOT_COUNT = 10;

    uint16_t health = 0;
    uint16_t max_health = 1;
    uint16_t energy = 0;
    uint16_t max_energy = 1;
    uint32_t coins = 0;
    uint16_t day = 1;
    uint16_t minutes = 0;
    int selected_slot = 0;
    // TODO(server): se llena con INVENTORY cuando el protocolo defina SlotInfo.
    std::array<Slot, SLOT_COUNT> hotbar{};
};

#endif  // CLIENT_GAME_PLAYER_STATUS_H_
