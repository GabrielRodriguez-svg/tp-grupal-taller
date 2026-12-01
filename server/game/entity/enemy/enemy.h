#ifndef __ENEMY_H__
#define __ENEMY_H__

#include <cstdint>
#include <optional>
#include <utility>
#include <vector>

#include "common/constants.h"
#include "common/entity/enemy_type.h"
#include "common/loader/enemy_config.h"
#include "server/game/entity/enemy/enemy_attack.h"
#include "server/game/entity/enemy/target_view.h"
#include "server/game/entity/entity.h"
#include "server/game/inventory/item/drop.h"
#include "server/game/random_generator.h"

class Enemy: public Entity {
protected:
    EnemyType type;
    uint16_t health;
    const uint16_t max_health;
    uint16_t damage;
    uint32_t state_ticks = 0;
    uint32_t blooded_ticks = 0;
    uint32_t attack_cooldown = 0;
    uint32_t spawn_group_id = 0;
    bool frenzy = false;
    bool blooded = false;
    std::optional<TargetView> target;
    float target_distance = 0.0f;

    virtual float movement_speed() const = 0;

    virtual float stop_distance() const = 0;

    virtual float attack_range() const = 0;

    virtual uint32_t attack_duration() const = 0;

    virtual uint32_t attack_cooldown_ticks() const = 0;

    Enemy(ZoneLocation&& location, EntityID id, Position&& position, Direction direction,
          EntityState state, EnemyConfig config, EnemyType type):
            Entity(std::move(location), id, std::move(position), direction, state),
            type(type),
            health(config.health),
            max_health(config.health),
            damage(config.damage) {}

public:
    EntityKind get_kind() const override;

    uint8_t get_subtype() const override = 0;

    void update(const CollisionChecker& checker) override;

    virtual void decide(const std::vector<TargetView>& players);

    virtual std::optional<EnemyAttack> try_attack();

    virtual uint32_t hurt_duration() const = 0;

    Rectangle local_hitbox() const override;

    Rectangle hitbox_at(const Position& position) const override;

    uint8_t flags() const override;

    virtual void take_damage(uint16_t amount);

    virtual bool is_invulnerable() const;

    bool is_dead() const;

    virtual std::vector<Drop> roll_drops(RandomGenerator& generator) const;

    virtual std::optional<uint32_t> revive_delay_ticks() const;

    EntityCollisionPolicy collision_policy() const override;

    void revive();

    virtual uint16_t get_damage() const;

    uint16_t get_health() const;

    uint16_t get_max_health() const;

    EnemyType get_enemy_type() const;

    uint32_t get_spawn_group_id() const;

    void set_spawn_group_id(uint32_t group_id);

    std::optional<EntityID> get_target_entity() const;

    void activate_frenzy();

    void mark_blooded();

    bool is_blooded() const;
};
#endif  // __ENEMY_H__
