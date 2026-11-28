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
#include "server/game/entity/collision_checker.h"
#include "server/game/entity/player/movement.h"
#include "server/game/entity/rectangle.h"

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

    uint32_t actual_state_duration = 0;
    uint32_t attack_cooldown = PLAYER_ATTACK_COOLDOWN;

    // necesario para expresar la velocidad en tiles por segundo
    double delta_time = std::chrono::duration<double>(TICK_PERIOD).count();

    bool is_connected = false;  // por default cada jugador está desconectado
    bool subscribed = false;    // por default cada jugador no está suscripto al world map


    void hurt();

    void handle_attack_state();

    void handle_hurt_state();

    void handle_dead_state();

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
    bool can_attack();

    // atacó a un enemigo. Empieza el estado de ataque en el player.
    void start_attack();

    // si está inconsciente. Es para que el world luego sepa ejecutar
    // si recover_from_unconscious() o recover_from_sleep() y comenzar el día.
    bool is_unconscious();

    // gasta energía al realizar una acción
    void spend_energy(uint16_t amount);

    // recibe daño de un enemigo
    void take_damage(uint16_t amount);

    // cambia la zona en la que se encuentra el jugador
    // por la zona que se encuentra en el target
    void change_zone(const TriggerTarget& target);

    // un booleano que indica si el jugador está en su cama
    bool is_sleeping() const;

    // recupera energía y vida luego de quedar inconsciente
    void recover_from_unconscious();

    // recupera toda la energia y vida luego de haber dormido
    void recover_from_sleep();

    const Appearance& get_appearance() const;

    const ZoneLocation& get_actual_location() const;

    // retorna un booleano si se pudo gastar la cantidad de monedas que
    // se quería gastar. Retorna false si ya no tenia más monedas
    // true caso contrario con las monedas ya gastadas
    bool spend_coins(uint16_t coins);

    // retorna la cantidad de monedas que hay actualmente en el jugador
    uint32_t get_actual_coins() const;

    // retorna la vitalidad del personaje
    // solo es de lectura, y es para mandar por socket
    // la vida maxima/actual y energía máxima/actual.
    const Vitals& get_vitals() const;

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
