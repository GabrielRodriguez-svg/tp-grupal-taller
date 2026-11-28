#include "animal.h"

#include <cstdint>

Animal::Animal(ZoneLocation&& location, EntityID id, Position&& position, Direction direction,
               EntityState state, AnimalType animal_type):
        Entity(std::move(location), id, std::move(position), direction, state),
        animal_type(animal_type) {
    if (animal_type == AnimalType::COW) {
        days_to_prduct = COW_DAYS_TO_PRODUCT;
    } else {
        days_to_prduct = CHICKEN_DAYS_TO_PRODUCT;
    }
}

EntityKind Animal::get_kind() const { return kind; }

uint8_t Animal::get_subtype() const { return static_cast<uint8_t>(animal_type); }

uint8_t Animal::flags() const {
    if (days_counter >= days_to_prduct) {
        return static_cast<uint8_t>(EntityFlags::ENTITY_FLAG_HAS_PRODUCT);
    }
    return static_cast<uint8_t>(EntityFlags::ENTITY_FLAG_NONE);
}

void Animal::reset_day_counter() { days_counter = 0; }

void Animal::advance_day() { days_counter += 1; }
