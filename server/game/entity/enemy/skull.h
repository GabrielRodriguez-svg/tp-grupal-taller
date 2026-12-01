#ifndef __SKULL_H__
#define __SKULL_H__

#include <cstdint>
#include <optional>
#include <vector>

#include "common/constants.h"
#include "common/entity/enemy_type.h"
#include "server/game/entity/collision_checker.h"
#include "server/game/entity/enemy/enemy.h"
#include "server/game/entity/enemy/enemy_attack.h"
#include "server/game/entity/position.h"
#include "server/game/entity/rectangle.h"

class Skull: public Enemy {
private:
    float flame_speed;
    float distance = 0.0f;
    float dx = 0.0f;
    float dy = 0.0f;
    std::optional<Position> target_position;
    uint32_t attack_state_ticks = 0;

    void refresh_target_info();

    void attack_state_tick();

protected:
    float movement_speed() const override;

    float stop_distance() const override;

    float attack_range() const override;

    uint32_t attack_duration() const override;

    uint32_t attack_cooldown_ticks() const override;

    uint32_t hurt_duration() const override {
        return 0;
    }  // no tiene hurt duration, es invulnerable

public:
    Skull(ZoneLocation&& location, EntityID id, Position&& position, Direction direction,
          EntityState state, EnemyConfig config, EnemyType skull_type);

    uint8_t get_subtype() const override;

    void set_target(const std::optional<Position>& target);

    void decide(const std::vector<TargetView>& players) override;

    uint8_t flags() const override;

    bool is_invulnerable() const override;

    Rectangle local_hitbox() const override;

    Rectangle hitbox_at(const Position& position) const override;

    void update(const CollisionChecker& checker) override;

    std::optional<EnemyAttack> try_attack() override;
};

#endif  // __SKULL_H__
