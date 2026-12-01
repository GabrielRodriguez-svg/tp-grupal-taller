#ifndef __PLAYER_H__
#define __PLAYER_H__

#include <cstdint>
#include <memory>
#include <string>
#include <utility>
#include <vector>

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
#include "common/protocol/game/game_operations.h"
#include "common/protocol/inventory/item_info.h"
#include "common/protocol/inventory/quality.h"
#include "server/game/action_result_game.h"
#include "server/game/entity/collision_checker.h"
#include "server/game/entity/player/movement.h"
#include "server/game/entity/rectangle.h"
#include "server/game/inventory/inventory_status.h"
#include "server/game/inventory/item/item.h"

#include "appearance.h"
#include "vitals.h"
#include "wallet.h"

static constexpr double BASE_SPEED = 2.5;  // 2.5 tiles por segundo; se puede modificar luego

class Player: public Entity {
private:
    Appearance appearance;
    std::string name;
    Wallet wallet;
    Inventory inventory;
    Vitals vitals;
    Movement movement;
    EntityID last_entity_interacted = 0;

    uint32_t actual_state_duration = 0;
    uint32_t attack_cooldown = 0;

    bool is_connected = false;  // por default cada jugador está desconectado
    bool subscribed = false;    // por default cada jugador no está suscripto al world map

    bool has_energy_for(uint16_t amount) const;

    void hurt();

    void handle_attack_state();

    void handle_hurt_state();

    void handle_using_tool_state();

    void update_timed_states();

    void update_movement_state(const CollisionChecker& collision_checker);

public:
    Player(ZoneLocation&& location, EntityID id, Position&& position, Direction direction,
           EntityState state, Appearance&& appear, const std::string& name, uint32_t wallet_amount,
           Inventory&& inventory, Vitals&& vitals);

    // conecta el jugador para señalar que el mismo ya está conectado jugando
    void connect();

    // si no está conectado no se actualiza (update) y por más que pase un día en medio
    // debería aparecer con la misma vida y energía del día anterior.
    void disconnect();

    // si el player está conectado; solo lo actualiza (update) una vez esté conectado
    bool connected() const;

    // se suscribe a recibir la posición de todos los jugadores del mapa.
    void subscribe();

    // se desuscribe para no recibir más la posición de todos los jugadores del mapa.
    void unsubscribe();

    // un booleano que indica si está suscripto para recibir la posición de todos
    // los jugadores en sus zonas
    bool subscribed_to_world_map() const;

    // booleano que indica si puede atacar o no.
    bool can_attack(uint16_t energy_cost) const;

    // atacó a un enemigo. Empieza el estado de ataque en el player.
    // pre-condición: Se tuvo que verificar que realmente se podía atacar con can_attack()
    void start_attack();

    // booleano que indica si puede usar la herramienta o no
    bool can_use_tool(uint16_t energy_cost) const;

    // está usando una herramienta. Empieza el estado de usando herramienta en el player
    // pre-condición: Se tuvo que verificar que realmente se podía empezar a usar la herramienta
    // con can_use_tool()
    void start_using_tool();

    // si está inconsciente. Es para que el world luego sepa ejecutar
    // si recover_from_unconscious() o recover_from_sleep() y comenzar el día.
    bool is_unconscious() const;

    void wake_up(bool slept_in_bed);

    // gasta energía al realizar una acción
    void spend_energy(uint16_t amount);

    // recibe daño de un enemigo
    void take_damage(uint16_t amount);

    // cambia la zona en la que se encuentra el jugador
    // por la zona que se encuentra en el target
    void change_zone(const TriggerTarget& target);

    // un booleano que indica si el jugador está en su cama
    bool is_sleeping() const;

    void start_sleeping();

    // recupera energía y vida luego de quedar inconsciente
    void recover_from_unconscious();

    // recupera toda la energia y vida luego de haber dormido
    void recover_from_sleep();

    bool is_inventory_full() const;

    bool can_put_in(const ItemType type, const uint8_t subtype, const Quality quality);

    InventoryResponse add_item(std::unique_ptr<Item>&& item, uint32_t amount_to_stack);

    InventoryResponse add_item_at_index(std::unique_ptr<Item>&& item, uint8_t slot_idx,
                                        uint32_t amount_to_stack);
    std::pair<std::unique_ptr<Item>, uint16_t> take_out_item(uint8_t slot_idx, uint16_t amount);

    ActionResultGame use_item(const uint8_t slow_idx, TilePosition& position, World& world);

    InventoryResponse swap_slots(const uint8_t slot_a, const uint8_t slot_b);

    std::vector<SlotInfo> inventory_slots();

    const Appearance& get_appearance() const;

    const std::string& get_name() const;

    const ZoneLocation& get_actual_location() const;

    void interact_entity(EntityID id);

    // retorna un booleano si se pudo gastar la cantidad de monedas que
    // se quería gastar. Retorna false si ya no tenia más monedas
    // true caso contrario con las monedas ya gastadas
    bool spend_coins(uint16_t coins);

    void add_coins(uint16_t coins);

    // retorna la cantidad de monedas que hay actualmente en el jugador
    uint32_t get_actual_coins() const;

    void increase_vitals_by_quarter();

    // retorna la vitalidad del personaje
    // solo es de lectura, y es para mandar por socket
    // la vida maxima/actual y energía máxima/actual.
    const Vitals& get_vitals() const;

    Vitals& get_vitals();

    // retorna la billetera del jugador de caracter de lecto-escritura
    // ideal si el jugadro compra algo y se gasta plata del mismo.
    Wallet& get_wallet();

    Inventory& get_inventory();

    const Inventory& get_inventory() const;

    // retorna la billetera del jugador de caracter de solo lectura
    // (solo cuando se manda la snapshot)
    const Wallet& get_wallet() const;

    Rectangle local_hitbox() const override;

    Rectangle hitbox_at(const Position& position) const override;

    void update(const CollisionChecker& collision_checker) override;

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
