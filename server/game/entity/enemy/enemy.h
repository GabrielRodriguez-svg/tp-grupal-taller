#ifndef __ENEMY_H__
#define __ENEMY_H__

#include <cstdint>
#include <random>
#include <utility>
#include <vector>

#include "common/loader/enemy_config.h"
#include "server/game/entity/enemy/enemy_attack.h"
#include "server/game/entity/enemy/target_view.h"
#include "server/game/entity/entity.h"
#include "server/game/inventory/item/drop.h"

class Enemy: public Entity {
protected:
    uint16_t health;
    const uint16_t max_health;
    uint16_t damage;
    uint32_t actual_state_ticks = 0;

public:
    Enemy(ZoneLocation&& location, EntityID id, Position&& position, Direction direction,
          EntityState state, EnemyConfig config):
            Entity(std::move(location), id, std::move(position), direction, state),
            health(config.health),
            max_health(config.health),
            damage(config.damage) {}

    EntityKind get_kind() const override;
    // void update(const CollisionChecker&) override; // timers + movimiento; NO decide

    // ---- IA ----
    // elige direccion/estado segun los jugadores de su zona
    virtual void decide(const std::vector<TargetView>& players);
    // si ataca en este tick, describe el ataque; nullopt si no
    virtual std::optional<EnemyAttack> try_attack();


    Rectangle local_hitbox() const override;

    Rectangle hitbox_at(const Position& position) const override;

    uint8_t flags() const override;


    // ---- dano y muerte ----
    virtual void take_damage(uint16_t amount);  // las calaveras lo ignoran

    virtual bool is_invulnerable() const;  // false por defecto

    bool is_dead() const;

    virtual std::vector<Drop> roll_drops(std::mt19937& rng) const;  // oro por defecto

    virtual std::optional<uint32_t> revive_delay_ticks() const;  // nullopt = no revive

    void revive();

    uint16_t get_damage() const;
};
#endif  // __ENEMY_H__
