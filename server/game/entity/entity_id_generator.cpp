#include "entity_id_generator.h"

#include <cstdint>

// no hacer nada, el ultimo id usado es 0
EntityIDGenerator::EntityIDGenerator() {}

EntityIDGenerator::EntityIDGenerator(const uint16_t last_id_used):
        counter(last_id_used), last_id_used(last_id_used) {}


uint16_t EntityIDGenerator::next() {
    ++counter;
    last_id_used = counter;
    return counter;
}

uint16_t EntityIDGenerator::last_used() const { return last_id_used; }
