#ifndef __RUNTIME_SUBZONE_H__
#define __RUNTIME_SUBZONE_H__

#include <map>
#include <memory>
#include <utility>
#include <variant>
#include <vector>

#include "../../../../common/map/runtime/subzone_info.h"
#include "../../../../common/map/tile_flags.h"
#include "../../../../common/map/tile_info.h"
#include "../../animal/animal.h"
#include "../tile_position.h"

#include "runtime_tile.h"

using TileContent = std::variant<std::monostate, Plant, PlacedDecoration, Ore>;

class RuntimeSubzone {
private:
    const SubzoneID id;
    std::map<TilePosition, RuntimeTile> runtime_content;

public:
    RuntimeSubzone(const SubzoneID& subzone, std::map<TilePosition, RuntimeTile>&& runtime_content);

    // retorna el id de la subzona
    SubzoneID get_id() const;

    // retorna un boleano que indica si se pudo ubicar o no. Si ya había un objeto ubicado en el
    // tile retorna false, de lo contrario true. pre-condicion:
    // * si el content que se recibe es una planta, el tile debe estar trabajado
    // * La posición debe ser una posición válida en la que ubicar objetos
    //   o en la que pueda ser trabajada
    bool set_tile_content(const TilePosition& position, TileContent&& content);

    // trabaja (arar) la tierra del tile
    // pre condicion:
    // * el position que se debe recibir es de tipo soil
    // * la position debe ser una posición válida donde la misma sea un tile ocupable por algo
    void till(const TilePosition& position);

    // booleano que indica si el tile de la posición recibida ya fue trabajada
    // pre-condicion:
    // * el position que se recibe debe ser de tipo soil
    // * la position debe ser una posición válida donde la misma sea un tile ocupable por algo
    bool is_tilled(const TilePosition& position) const;

    // retorna una referencia al RuntimeTile de lecto-escritura
    // pre-condición: el position debe ser una posición válida dentro de la subzona
    // donde en la misma cambie dinámicamente.
    RuntimeTile& get_tile(const TilePosition& position);

    // retorna una referencia al RuntimeTile de solo lectura
    // pre-condición: el position debe ser una posición válida dentro de la subzona
    // donde en la misma cambie dinámicamente.
    const RuntimeTile& get_tile(const TilePosition& position) const;

    // remueve el content que habia en la posición
    // pre-condición: el position debe ser una posición válida donde puede cambiar dinámicamente
    // observacion: La zone estática o algún objeto que una la zona estática con la dinámica
    // es la encargada de la precondición
    bool remove_tile_content(const TilePosition& position);

    // devuelve un puntero a todas las plantas de la zona
    std::vector<Plant*> get_all_plants();

    // retorna los pares de position y el tile de toda la subzona. El retorno
    // es de solo lectura y no es posible modificar
    std::vector<std::pair<const TilePosition*, const RuntimeTile*>> get_tiles() const;

    // devuelve la info de todos los tiles con su respectivo content (tenga o no)
    // recibe como parámetro el minuto del día actúal
    std::vector<TileRuntimeInfo> list_tiles_with_content(int current_time_minutes) const;
};

#endif  // __RUNTIME_SUBZONE_H__
