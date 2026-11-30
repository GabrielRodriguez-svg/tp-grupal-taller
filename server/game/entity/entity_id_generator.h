#ifndef __ENTITY_GENERATOR_ID_H__
#define __ENTITY_GENERATOR_ID_H__

#include <cstdint>

class EntityIDGenerator {
private:
    uint16_t counter = 0;
    uint16_t last_id_used = 0;

public:
    // genera el counter inicial con el ultimo id usado
    // la idea de éste caso es que al guardar una partida, se guarde el ultimo id de entidad usado
    // entonces al cargar el juego, si ya estaba creado nomas cargamos ese contador y no se
    // pisan los id de todas las entidades
    explicit EntityIDGenerator(const uint16_t last_id_used);

    // genera un counter inicial con 0;
    EntityIDGenerator();

    uint16_t next();

    uint16_t last_used() const;
};

#endif  // __ENTITY_GENERATOR_ID_H__
