#include "animal.h"

#include <cstdint>
#include <utility>
#include <vector>

#include "common/constants.h"
#include "common/entity/animal_type.h"
#include "common/entity/entity_flags.h"
#include "common/entity/entity_kind.h"
#include "common/entity/entity_state.h"
#include "common/protocol/game/direction.h"
#include "common/protocol/game/game_operations.h"
#include "server/game/entity/collision_checker.h"
#include "server/game/entity/entity.h"
#include "server/game/entity/position.h"
#include "server/game/entity/rectangle.h"
#include "server/game/map/zone_location.h"
#include "server/game/random_generator.h"

Animal::Animal(ZoneLocation&& location, EntityID id, Position&& position, Direction direction,
               EntityState state, AnimalType animal_type, RandomGenerator& generator):
        Entity(std::move(location), id, std::move(position), direction, state),
        animal_type(animal_type),
        generator(generator) {
    if (animal_type == AnimalType::COW) {
        days_to_product = COW_DAYS_TO_PRODUCT;
    } else {
        days_to_product = CHICKEN_DAYS_TO_PRODUCT;
    }
}

std::vector<Direction> Animal::random_directions() {
    std::vector<Direction> directions{Direction::RIGHT, Direction::LEFT, Direction::UP,
                                      Direction::DOWN};
    generator.shuffle(directions);
    return directions;
}

void Animal::choose_direction(const CollisionChecker& checker) {
    for (const auto direction: random_directions()) {
        const auto next = movement.calculate_next_position(position, direction,
                                                           ANIMAL_BASE_SPEED * delta_time);
        if (!checker.can_move_to(*this, next, collision_policy())) {
            continue;
        }
        position = next;
        set_direction(direction);
        set_new_state(EntityState::WALKING);
        return;
    }

    set_direction(Direction::NONE);
    set_new_state(EntityState::IDLE);
}

EntityKind Animal::get_kind() const { return EntityKind::ANIMAL; }

AnimalType Animal::get_animal_type() const { return animal_type; }

ProductType Animal::get_product_type() const {
    return animal_type == AnimalType::COW ? ProductType::MILK : ProductType::EGG;
}

uint8_t Animal::get_subtype() const { return static_cast<uint8_t>(animal_type); }

uint8_t Animal::flags() const {
    if (has_product()) {
        return static_cast<uint8_t>(EntityFlags::ENTITY_FLAG_HAS_PRODUCT);
    }
    return static_cast<uint8_t>(EntityFlags::ENTITY_FLAG_NONE);
}

EntityCollisionPolicy Animal::collision_policy() const { return EntityCollisionPolicy::NONE; }

Rectangle Animal::local_hitbox() const {
    return Rectangle{.width = ANIMAL_WIDTH,
                     .height = ANIMAL_HEIGHT,
                     .x = position.get_x() + ANIMAL_OFFSET_X,
                     .y = position.get_y() + ANIMAL_OFFSET_Y};
}

Rectangle Animal::hitbox_at(const Position& candidate) const {
    return Rectangle{.width = ANIMAL_WIDTH,
                     .height = ANIMAL_HEIGHT,
                     .x = candidate.get_x() + ANIMAL_OFFSET_X,
                     .y = candidate.get_y() + ANIMAL_OFFSET_Y};
}

void Animal::update(const CollisionChecker& checker) {
    if (movement_timer == 0) {
        movement_timer =
                generator.get_random_int(ANIMAL_DIRECTION_MIN_TICKS, ANIMAL_DIRECTION_MAX_TICKS);
        choose_direction(checker);
        return;
    }

    --movement_timer;
    if (direction == Direction::NONE) {
        return;
    }

    const auto next =
            movement.calculate_next_position(position, direction, ANIMAL_BASE_SPEED * delta_time);
    if (checker.can_move_to(*this, next, collision_policy())) {
        position = next;
        return;
    }

    movement_timer = 0;
    set_direction(Direction::NONE);
    set_new_state(EntityState::IDLE);
}

bool Animal::has_product() const { return pending_products > ANIMAL_NO_PENDING_PRODUCTS; }

bool Animal::collect_product() {
    if (!has_product()) {
        return false;
    }
    --pending_products;
    if (animal_type == AnimalType::COW) {
        days_counter = 0;
    }
    return true;
}

void Animal::reset_day_counter() { days_counter = 0; }

void Animal::advance_day() {
    if (animal_type == AnimalType::COW) {
        if (has_product()) {
            return;
        }
        ++days_counter;
        if (days_counter >= days_to_product) {
            pending_products = ANIMAL_PRODUCT_BATCH_SIZE;
        }
        return;
    }

    if (pending_products < UINT16_MAX) {
        ++pending_products;
    }
}
