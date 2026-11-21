#ifndef __ANIMAL_H__
#define __ANIMAL_H__

#include <cstdint>
#include <utility>

#include "../../../../common/constants.h"
#include "../../../../common/entity/animal_type.h"
#include "../../../../common/entity/entity_flags.h"
#include "../../../../common/entity/entity_kind.h"
#include "../entity.h"

class Animal: Entity {
private:
    EntityKind kind = EntityKind::ANIMAL;
    AnimalType animal_type;
    uint8_t days_to_prduct;
    uint8_t days_counter = 0;

public:
    Animal(ZoneLocation&& location, EntityID id, Position&& position, Direction direction,
           EntityState state, AnimalType animal_type);

    EntityKind get_kind() const override;

    uint8_t get_subtype() const override;

    uint8_t flags() const override;

    void reset_day_counter();

    void advance_day();
};


#endif  // __ANIMAL_H__
