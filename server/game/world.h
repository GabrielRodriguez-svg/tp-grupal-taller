#ifndef __WORLD_H__
#define __WORLD_H__

#include <cstdint>
#include <map>
#include <memory>
#include <optional>
#include <random>
#include <set>
#include <string>
#include <utility>
#include <variant>
#include <vector>

#include "common/constants.h"
#include "common/loader/enemies_config.h"
#include "common/loader/trigger_target.h"
#include "common/map/tile_info.h"
#include "common/map/zone_type.h"
#include "common/protocol/game/game_operations.h"
#include "common/protocol/game/server_to_client/world_map.h"
#include "common/protocol/inventory/ore_type.h"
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
#include "map/zone_location.h"
#include "plant/plant.h"
#include "server/game/dungeon_rules.h"
#include "server/game/entity/animal/animal.h"
#include "server/game/entity/collision_checker.h"
#include "server/game/entity/enemy/enemy.h"
#include "server/game/entity/entity_id_generator.h"
#include "server/game/entity/npc/npc.h"
#include "server/game/entity/player/player.h"
#include "server/game/entity/rectangle.h"
#include "server/game/game_clock.h"
#include "server/game/inventory/chest.h"
#include "server/game/inventory/item/ore/ore.h"
#include "server/game/map/entity_obstacle.h"
#include "server/game/random_generator.h"
#include "server/game/world_events.h"

#include "action_result_game.h"
#include "map_catalog.h"


class World {
private:
    const GameMap& static_map;  // mapa estatico, compartido entre partidas
    Properties properties;
    RuntimeMap dynamic_map;  // mapa dinamico, propio de esta partida
    const GameClock& clock;
    RandomGenerator& generator;
    EntityIDGenerator& id_generator;
    const EnemiesConfig* enemies_config;
    DungeonRules dungeon_rules;

    std::map<EntityID, std::unique_ptr<Entity>> entities;
    std::set<SubzoneID> spawned_dungeon_rooms;
    std::set<SubzoneID> initialized_dungeon_rooms;
    std::set<EntityID> processed_enemy_deaths;
    std::map<EntityID, ZoneLocation> gravely_wounded_players;
    uint32_t next_enemy_group_id = 1;

    WorldEvents world_events;
    int last_minute_checked = -1;  // mismo tipo que clock.minute_of_day()


    void add_npc(EntityID id, std::unique_ptr<Npc>&& npc);

    void add_npcs();

    void add_animal(AnimalType type, Position&& position);

    void add_enemy(std::unique_ptr<Enemy>&& enemy);

    bool spawn_enemy(EnemyType type, SubzoneID room, std::vector<Position>& spawn_positions,
                     uint32_t group_id);

    std::optional<Position> random_spawn_position(const ZoneType& zone, SubzoneID subzone,
                                                  float width, float height, float offset_x,
                                                  float offset_y,
                                                  const std::vector<Position>& spawn_positions);

    void initialize_dungeon_resources(SubzoneID room);

    void place_ore_drop(const ZoneLocation& location, OreType type);

    void spawn_orc_horde(SubzoneID room);

    EnemyConfig enemy_config(EnemyType type) const;

    bool is_placeable(const ZoneType& zone, const SubzoneID& subzone,
                      const TilePosition& position) const;

    ActionResultGame validate_farm_tile(const ZoneType& zone, const TilePosition& position) const;

    bool is_valid_dungeon_room(SubzoneID room) const;

public:
    World(const GameMap& static_map, RuntimeMap&& dynamic_map, const GameClock& clock,
          RandomGenerator& generator, EntityIDGenerator& id_generator,
          const EnemiesConfig* enemies_config = nullptr);

    /*
        TICK
    */

    // se llama en cada tick. Actualiza las entidades y, cuando cambio el minuto del dia,
    // revisa las plantas (NEEDS_WATER / WATERED) y anota los cambios en los eventos.
    void update(CollisionChecker& collision_checker, const std::vector<Player*>& players = {});

    void spawn_dungeon_enemies(SubzoneID room);

    void reset_dungeon_room(SubzoneID room);

    uint8_t add_animals(AnimalType type, uint8_t amount);

    std::optional<ProductType> animal_product_type(EntityID animal_id) const;

    bool collect_animal_product(EntityID animal_id);

    bool has_skull(SubzoneID room) const;

    const std::map<EntityID, std::unique_ptr<Entity>>& get_entities() const;

    bool damage_enemies(Player& player, const TilePosition& tile, uint16_t damage);

    // se llama al empezar el dia: crecimiento de las plantas, produccion de los animales,
    // regeneracion de minerales, etc. Anota sus cambios en los eventos.
    void advance_day();

    // devuelve los eventos acumulados y deja la lista vacia
    std::vector<WorldEvent> take_events();

    std::vector<TileChangedEvent> take_tile_change_events();

    std::vector<TileRuntimeInfo> take_tile_changes();

    /*
        FARM OPERATIONS
    */

    // trabaja la tierra en la posicion recibida.
    ActionResultGame till(const ZoneType& zone, const TilePosition& position);

    // siembra la planta en la posicion recibida. La posicion debe ser un tile sembrable
    // (SOIL) y estar trabajado.
    ActionResultGame plant(const ZoneType& zone, const TilePosition& position,
                           const std::unique_ptr<Seed>& seed);

    // riega la planta en la posicion recibida.
    // Valores de retorno:
    // OK = todo salio correctamente
    // NOT_ALLOWED_HERE = la zona no es de tipo farm
    // INVALID_TARGET = posicion invalida; el tile no es de tipo SOIL; el tile no tiene una planta
    // NOT_READY = la planta no necesita agua
    ActionResultGame water_plant(const ZoneType& zone, const TilePosition& position);

    // cosecha la planta en la posicion recibida. Retorna un par:
    //   - ActionResultGame: el resultado de la accion
    //   - std::unique_ptr<Crop>: la cosecha con su calidad; nullptr si la planta no estaba
    //     lista para ser cosechada
    std::pair<ActionResultGame, std::unique_ptr<Crop>> harvest(const ZoneType& zone,
                                                               const TilePosition& position);

    // ubica la decoracion en la posicion recibida. Falla si ya hay un objeto que ocupa
    // esa posicion o si no es una posicion valida.
    ActionResultGame place_decoration(const ZoneType& zone, const TilePosition& position,
                                      const std::unique_ptr<Decoration>& decoration);

    // ubica un cofre vacio en la posicion recibida (los cofres tienen la misma cantidad de slots).
    // Falla si la posicion no es valida para ubicar o ya hay una decoracion.
    ActionResultGame place_chest(const ZoneType& zone, const TilePosition& position);

    /*
        DUNGEON OPERATIONS
    */

    // extrae el mineral de la posicion. Retorna el resultado y el mineral (nullptr si fallo).
    std::pair<ActionResultGame, std::unique_ptr<Ore>> extract_ore(const ZoneType& zone,
                                                                  const SubzoneID& subzone,
                                                                  const TilePosition& position);

    // tipo de mineral que hay en la posicion, sin extraerlo (nullopt si no hay ninguno).
    // Sirve para verificar si entra en el inventario antes de extraer.
    std::optional<OreType> type_of_ore_at(const ZoneType& zone, const SubzoneID& subzone,
                                          const TilePosition& position) const;

    Chest* get_chest(const ZoneLocation& location, const TilePosition& position);

    /*
        CONSULTAS PARA EL PROTOCOLO
    */

    // capas estaticas de la zona (con subzone = 0)
    std::vector<LayerInfo> get_static_zone(const ZoneType& zone) const;

    // capas estaticas de la zona y subzona especificadas, con sus respectivos tiles
    std::vector<LayerInfo> get_static_zone(const ZoneType& zone, const SubzoneID& subzone) const;

    std::vector<ServerOp::ZoneMap> get_world_map() const;

    // tiles dinamicos de la zona (con subzone = 0)
    std::vector<TileRuntimeInfo> get_runtime_zone(const ZoneType& zone) const;

    // tiles dinamicos de la zona y subzona especificadas
    std::vector<TileRuntimeInfo> get_runtime_zone(const ZoneType& zone,
                                                  const SubzoneID& subzone) const;

    const Dimension& get_zone_dimensions(const ZoneType& zone) const;

    bool is_bed_tile(const ZoneLocation& location, const TilePosition& position) const;

    std::vector<TilePosition> get_bed_tiles() const;

    /*
        CONSULTAS PARA MOVIMIENTO Y COLISIONES (las usa el CollisionChecker)
    */

    // true si se puede caminar sobre el tile. False si esta fuera de rango o hay algo que
    // bloquea (capas estaticas o contenido dinamico).
    bool is_walkable(const ZoneType& zone, const SubzoneID& subzone,
                     const TilePosition& position) const;

    // true si el tile es bloqueante en la zona y subzona especificadas
    bool is_tile_blocking(const ZoneType& zone, const SubzoneID& subzone, const uint16_t x_tile_pos,
                          const uint16_t y_tile_pos) const;

    // hitboxes de los obstaculos de la zona y subzona que estan cerca del area
    // (cerca = 2 tiles en las 4 direcciones). El collision checker las usa para verificar
    // que no colisione con ninguna.
    std::vector<EntityObstacle> get_obstacle_hitboxes(const ZoneType& zone,
                                                      const SubzoneID& subzone,
                                                      const Rectangle& area,
                                                      EntityID ignore_entity = 0) const;

    bool has_trigger(const ZoneType& zone, const SubzoneID& subzone, const uint16_t x_tile_pos,
                     const uint16_t y_tile_pos) const;

    // pre-condicion: que se haya verificado antes que el tile tenga un trigger (has_trigger)
    const TriggerTarget& get_trigger_target(const ZoneType& zone, const SubzoneID& subzone,
                                            const uint16_t x_tile_pos,
                                            const uint16_t y_tile_pos) const;

    bool is_in_range(const ZoneType& type, const uint16_t x_tile_post,
                     const uint16_t y_tile_pos) const;

    /*
        DESACTIVADO POR EL MOMENTO
    */

    // remueve la decoracion en la posicion recibida (false si no hay ninguna)
    // ActionResultGame remove_decoration(const TilePosition& position);

    // abre el cofre de la posicion: bool (hay exactamente un cofre) y los SlotInfo de sus slots
    // std::pair<ActionResultGame, std::vector<SlotInfo>> open_chest(const TilePosition& position);

    // agrega un animal a la granja (false si la capacidad de ese tipo ya llego al maximo)
    // bool add_animal(const AnimalType& animal_type);

    // remueve un animal de la granja (false si no habia ninguno de ese tipo)
    // bool remove_animal(const AnimalType& animal_type);

    // ordenia la vaca de la posicion: bool (hay exactamente una vaca) y el producto
    // (nullptr si no estaba lista)
    // std::pair<bool, std::unique_ptr<Product>> milk_cow(const TilePosition& position);
};


#endif  // __WORLD_H__
