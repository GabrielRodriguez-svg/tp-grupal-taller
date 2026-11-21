#include "entity_id_generator.h"

// no hacer nada, el ultimo id usado es 0
EntityIDGenerator::EntityIDGenerator() {}

EntityIDGenerator::EntityIDGenerator(const uint16_t last_id_used):
        counter(last_id_used), last_id_used(last_id_used) {}


uint16_t EntityIDGenerator::next() {
    auto next_id = counter + 1;
    last_id_used = next_id;
    return next_id;
}

uint16_t EntityIDGenerator::last_used() const { return last_id_used; }
