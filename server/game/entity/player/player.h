#ifndef __PLAYER_H__
#define __PLAYER_H__

#include <cstdint>
#include <string>
#include <utility>

#include "../../../../common/constants.h"
#include "../../../../common/entity/entity_flags.h"
#include "../../../../common/loader/trigger_target.h"
#include "../../../../common/map/zone_type.h"
#include "../../../../common/protocol/game/direction.h"
#include "../../inventory/inventory.h"
#include "../../map/tile_position.h"
#include "../../map/zone_location.h"
#include "../entity.h"
#include "../position.h"
#include "server/game/entity/rectangle.h"

#include "appearance.h"
#include "vitals.h"
#include "wallet.h"

class Player: public Entity {
private:
    Appearance appearance;
    std::string name;
    Wallet wallet;
    Vitals vitals;
    Inventory inventory;
    
    bool is_connected = false;  // por default cada jugador está desconectado
    bool subscribed = false;    // por default cada jugador no está suscripto al world map


public:
    Player(ZoneLocation&& location, EntityID id, Position&& position, Direction direction,
           EntityState state, Appearance&& appear, const std::string& name, uint32_t wallet_amount,
           Inventory&& inventory, Vitals&& vitals);

    Position next_position(const Direction& direction, uint32_t dt) const;

    void connect();
    
    void disconnect();
    
    bool connected() const;

    void subscribe();

    void unsubscribe();

    bool subscribed_to_world_map() const;

    void change_zone(const TriggerTarget& target);
    
    const Appearance& get_appearance() const;
    
    const ZoneLocation& get_actual_location() const;
    
    
    Vitals& get_vitals();
    
    const Vitals& get_vitals() const;
    
    // const Position& get_position() const;
    // TilePosition get_tile_position() const;

    // retorna la billetera del jugador de caracter de lecto-escritura
    // ideal si el jugadro compra algo y se gasta plata del mismo.
    Wallet& get_wallet();

    Inventory& get_inventory();
    
    const Inventory& get_inventory() const;

    // retorna la billetera del jugador de caracter de solo lectura
    // (solo cuando se manda la snapshot)
    const Wallet& get_wallet() const;

    Rectangle local_hitbox() const override;

    EntityKind get_kind() const override;

    uint8_t get_subtype() const override;

    uint8_t flags() const override;

    ~Player() override;

    Player(const Player&) = delete;
    Player& operator=(const Player&) = delete;
    Player(Player&&) = default;
    Player& operator=(Player&&) = default;
};

#endif  // __PLAYER_H__
