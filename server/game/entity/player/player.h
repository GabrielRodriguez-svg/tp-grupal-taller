#ifndef __PLAYER_H__
#define __PLAYER_H__

#include <cstdint>
#include <string>
#include <utility>

#include "../../../../common/loader/trigger_target.h"
#include "../../../../common/map/zone_type.h"
#include "../../../../common/protocol/game/direction.h"
#include "../../inventory/inventory.h"
#include "../../map/tile_position.h"

#include "appearance.h"
#include "position.h"
#include "vitals.h"
#include "wallet.h"
#include "zone_location.h"

class Player {
private:
    ZoneLocation actual_location;

    Position position;
    Appearance appearance;
    std::string name;
    Wallet wallet;
    Vitals vitals;
    Inventory inventory;
    
    bool is_connected = false;  // por default cada jugador está desconectado
    
public:
    Player(Position&& position, Appearance&& appear, ZoneLocation&& location,
           const std::string& name, uint32_t wallet_amount, Inventory&& inventory);
           
    Position next_position(const Direction& direction, uint32_t dt) const;

    void connect();
    
    void disconnect();
    
    bool connected() const;
    
    void set_position(Position&& new_position);

    void change_zone(const TriggerTarget& target);
    
    const Appearance& get_appearance() const;
    
    const ZoneLocation& get_actual_location() const;
    
    const Position& get_position() const;

    Vitals& get_vitals();
    
    const Vitals& get_vitals() const;

    TilePosition get_tile_position() const;

    // retorna la billetera del jugador de caracter de lecto-escritura
    // ideal si el jugadro compra algo y se gasta plata del mismo.
    Wallet& get_wallet();

    // retorna la billetera del jugador de caracter de solo lectura
    // (solo cuando se manda la snapshot)
    const Wallet& get_wallet() const;

    /*

        Inventario --> to do

    */
};

#endif  // __PLAYER_H__
