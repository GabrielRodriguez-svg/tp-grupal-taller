#ifndef CLIENT_GAME_PLAYER_STATUS_H_
#define CLIENT_GAME_PLAYER_STATUS_H_

#include <array>

/*
    Datos del jugador que muestra el HUD (monedas, energia, hora e inventario).
*/
struct PlayerStatus {
    enum class Icon { NONE, AXE, PICKAXE, SHOVEL, SWORD, BASKET, COUNT };

    struct Slot {
        Icon icon;
        int amount;
    };

    static constexpr int SLOT_COUNT = 10;

    // TODO(server): todo esto es falso hasta que existan los mensajes del servidor
    int coins = 500;
    int energy = 180;
    int max_energy = 270;
    int day = 1;
    int minutes = 6 * 60;
    int selected_slot = 0;
    std::array<Slot, SLOT_COUNT> hotbar = {{{Icon::AXE, 1},
                                            {Icon::PICKAXE, 1},
                                            {Icon::SHOVEL, 1},
                                            {Icon::SWORD, 1},
                                            {Icon::BASKET, 1}}};
};

#endif  // CLIENT_GAME_PLAYER_STATUS_H_
