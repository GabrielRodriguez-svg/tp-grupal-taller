#ifndef __WORLD_H__
#define __WORLD_H__

#include <cstdint>
#include <memory>
#include <random>
#include <string>
#include <utility>
#include <variant>
#include <vector>

#include "common/constants.h"
#include "common/loader/trigger_target.h"
#include "common/map/zone_type.h"
#include "inventory/item/crop/crop.h"
#include "inventory/item/decoration/decoration.h"
#include "inventory/item/product/product.h"
#include "inventory/item/seed/seed.h"
#include "map/game_map.h"
#include "map/properties.h"
#include "map/runtime/runtime_map.h"
#include "map/subzone.h"
#include "map/tile_position.h"
#include "map/zone.h"
#include "plant/plant.h"
#include "server/game/entity/rectangle.h"

#include "action_result_game.h"
#include "map_catalog.h"

class World {
private:
    const GameMap& static_map;
    Properties properties;
    RuntimeMap dynamic_map;
    std::mt19937 generator{std::random_device{}()};


    const bool is_placeable(const ZoneType& zone, const SubzoneID& subzone,
                            const TilePosition& position) const;

public:
    World(const GameMap& static_map, RuntimeMap&& dynamic_map);

    /*
        FARM OPERATIONS
    */

    // trabaja la tierra en la posición recibida por parámetro.
    // retora un booleano que indica si es posible trabajar sobre esa tierra.
    // si no es posible, retorna false; caso contrario true.
    ActionResultGame till(const ZoneType& zone, const TilePosition& position);

    // siembra la planta en la posición recibida por parámetro.
    // retorna un booleano que indica si fue sembrada correctamente
    // para que la misma retorne true la posición recibida por parámetro
    // debe ser un tile sembrable y ya esté trabajada, caso contrario retorna false.
    ActionResultGame plant(const ZoneType& zone, const TilePosition& position,
                           const std::unique_ptr<Seed>& seed);

    // riega la planta en la posición recibida por parámetro.
    // Valores de retorno:
    // OK = Todo salió correctamente
    // NOT_ALLOWED_HERE = la zona no es de tipo farm
    // INVALID_TARGET = posicion invalida; el tile no es de tipo SOIL; el tile no tiene una planta;
    // NOT_READY = la planta no necesita agua
    ActionResultGame water_plant(const ZoneType& zone, const TilePosition& position, int now);

    // cosecha la planta en la posición recibida por parámetro
    // retorna un pair que indica lo siguiente:
    //      - ActionResultGame: el resultado al intentar realizar la acción
    //      - std::unique_ptr<Crop>: un puntero a la cosecha de la planta con su calidad.
    //        si la planta no estába lista para ser cosechada, devuelve un nullptr; caso constario
    //        devuelve el puntero a la cosecha.
    std::pair<ActionResultGame, std::unique_ptr<Crop>> harvest(const ZoneType& zone,
                                                               const TilePosition& position,
                                                               int now);

    // ubica la decoración en la posición recibida por parámetro.
    // devuelve un booleano que indica si se pudo ubicar, donde da false si o ya hay un objecto
    // que ocupa esa posición o no es una posición válida.
    ActionResultGame place_decoration(const ZoneType& zone, const TilePosition& position,
                                      const std::unique_ptr<Decoration>& decoration);

    // ubica un cofre vacío en la posición recibida por parámetro.
    // retorna un booleano que indica si se pudo ubicar correctamente el cofre.
    // es false si anteriormente o la posición no es válida para ubicar o ya hay una decoración
    // caso contrario, devuelve true.
    ActionResultGame place_chest(
            const ZoneType& zone,
            const TilePosition& position);  // los cofres tienen la misma cantidad de slots

    // remmueve la decoración en la posición recibida por parámetro
    // retorna un booleano que si en la posición reciba por parámetro no hay ninguna decoración
    // retorna false, caso contrario si hay una entonces se la remueve.
    // -- por el momento desactivado --
    // ActionResultGame remove_decoration(const TilePosition& position);

    // abre el cofre que está en la posicion recibida por parámetro
    // retorna un par que indica lo siguiente:
    //      - bool: indica si en la posicion recibida por parámetro hay exactamente un cofre
    //      - std::vector<SlotInfo>: la información de cada slot de ese cofre. Si
    //        resulta que no había un cofre en la posición recibida por parámetro
    //        retorna un vector vacío.
    // -- por el momento desactivado --
    // std::pair<ActionResultGame, std::vector<SlotInfo>> open_chest(const TilePosition& position);

    /*
        ANIMAL OPERATIONS
    */

    // * Agrega un animal a la granja.
    // * No verifica si le alcanza al jugador la compra de animales, retorna un booleano
    //   indicando si se pudo agregar correctamente el animal. Retorna false cuando no, debido
    //   a que la capacidad ese tipo de animal alcanzó el máximo
    //   retorna true en caso contrario.
    // -- por el momento desactivado --
    // bool add_animal(const AnimalType& animal_type);

    // * Remueve un animal de la granja.
    // * Si no había ningún animal de ese tipo retorna false, caso contrario
    //   retorna true en caso de éxito al removerlo.
    // -- por el momento desactivado --
    // bool remove_animal(const AnimalType& animal_type);

    // Ordenia la vaca que están en la posicion recibida por parámetro
    // retorna un par que indica lo siguiente:
    //      - bool: indica si en la posición recibida hay exactamente una vaca para ordeniar
    //      - std::unique_ptr<Product>: indica el puntero al producto luego de ordeniar (la leche)
    //          éste último devuelve nullptr si la vaca no está lista para ser ordeniada
    //          de lo contrario devuelve el puntero a el producto leche.
    // -- por el momento desactivado --
    // std::pair<bool, std::unique_ptr<Product>> milk_cow(const TilePosition& position);


    /*

        GENERAL

    */

    // retorna un booleano que indica si dada la posición del tile
    // es posible caminar sobre la misma.
    // si hay objectos, o si está fuera de rango retorna false; caso contrario
    // true
    bool is_walkable(const ZoneType& zone, const SubzoneID& subzone,
                     const TilePosition& position) const;

    // retorna la zona estática del tipo especificado.
    // internamente llama a la función get_static_zone con subzone = 0
    std::vector<LayerInfo> get_static_zone(const ZoneType& zone) const;

    // retorna la zona estática del tipo y subzona especificada.
    // son capas con sus respectivos tiles
    std::vector<LayerInfo> get_static_zone(const ZoneType& zone, const SubzoneID& subzone) const;

    std::vector<TileRuntimeInfo> get_runtime_zone(const ZoneType& zone,
                                                  int current_time_minutes) const;

    std::vector<TileRuntimeInfo> get_runtime_zone(const ZoneType& zone, const SubzoneID& subzone,
                                                  int current_time_minutes) const;


    const Dimension& get_zone_dimensions(const ZoneType& zone) const;


    /* MÉTODOS PARA COLLISION CHECKER*/

    // dado un tile, devuelve un booleano si en la zona, subzona especificada la posicion
    // del tile es bloqueante
    bool is_tile_blocking(const ZoneType& zone, const SubzoneID& subzone, const uint16_t x_tile_pos,
                          const uint16_t y_tile_pos) const;


    // devuelve las hitbox de la zona; subzona especificada que esén cerca del area.
    // la constante para definir cerca es: 2 tiles de cercanía en las 4 direcciones
    // lo ideal es que el collision checker obtenga éstas hitboxes y verifique que no colisiones con
    // ninguna
    std::vector<Rectangle> get_obstacle_hitboxes(const ZoneType& zone, const SubzoneID& subzone,
                                                 const Rectangle& area) const;

    // pre-condición: que se haya verificado antes que la position del tile tenga un trigger
    const TriggerTarget& get_trigger_target(const ZoneType& zone, const SubzoneID& subzone,
                                            const uint16_t x_tile_pos,
                                            const uint16_t y_tile_pos) const;

    bool has_trigger(const ZoneType& zone, const SubzoneID& subzone, const uint16_t x_tile_pos,
                     const uint16_t y_tile_pos) const;
};


#endif  // __WORLD_H__
