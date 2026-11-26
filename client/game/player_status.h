#ifndef CLIENT_GAME_PLAYER_STATUS_H_
#define CLIENT_GAME_PLAYER_STATUS_H_

#include <cstdint>

/*
    Datos del jugador que muestra el HUD (monedas, energia, hora e inventario).
*/
struct PlayerStatus {
    uint16_t health = 0;
    uint16_t max_health = 1;
    uint16_t energy = 0;
    uint16_t max_energy = 1;
    uint32_t coins = 0;
    uint16_t day = 1;
    uint16_t minutes = 0;
};

#endif  // CLIENT_GAME_PLAYER_STATUS_H_
