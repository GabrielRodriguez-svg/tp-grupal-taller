#ifndef __ANIMAL_H__
#define __ANIMAL_H__

#include <cstdint>
#include <utility>
#include <vector>

#include "../../../../common/constants.h"
#include "../../../../common/entity/animal_type.h"
#include "../../../../common/entity/entity_flags.h"
#include "../../../../common/entity/entity_kind.h"
#include "../../../../common/protocol/inventory/product_type.h"
#include "../entity.h"
#include "server/game/entity/collision_checker.h"
#include "server/game/entity/player/movement.h"
#include "server/game/random_generator.h"

class Animal: public Entity {
private:
    AnimalType animal_type;
    Movement movement;
    RandomGenerator& generator;
    uint8_t days_to_product;
    uint8_t days_counter = 0;
    uint16_t pending_products = 0;
    uint32_t movement_timer = 0;

    std::vector<Direction> random_directions();

    void choose_direction(const CollisionChecker& checker);

public:
    Animal(ZoneLocation&& location, EntityID id, Position&& position, Direction direction,
           EntityState state, AnimalType animal_type, RandomGenerator& generator);

    EntityKind get_kind() const override;

    AnimalType get_animal_type() const;

    ProductType get_product_type() const;

    uint8_t get_subtype() const override;

    uint8_t flags() const override;

    Rectangle local_hitbox() const override;

    Rectangle hitbox_at(const Position& position) const override;

    EntityCollisionPolicy collision_policy() const override;

    void update(const CollisionChecker& checker) override;

    bool has_product() const;

    bool collect_product();

    void reset_day_counter();

    void advance_day();
};


#endif  // __ANIMAL_H__
