#ifndef __RUNTIME_ZONE_H__
#define __RUNTIME_ZONE_H__

#include <cstdint>
#include <map>
#include <memory>
#include <utility>
#include <variant>
#include <vector>

#include "../../../../common/map/zone_type.h"

#include "runtime_subzone.h"

using SubzoneID = uint8_t;

class RuntimeZone {
private:
    ZoneType type;
    std::map<SubzoneID, RuntimeSubzone> runtime_subzones;

public:
    RuntimeZone(const ZoneType& type, std::map<SubzoneID, RuntimeSubzone>&& runtime_subzones);

    ZoneType get_type() const;

    // retorna la subzona dinámica
    // internamente llama a get_subzone con subzone = 0
    // cumple los mismos criterios de retorno
    const RuntimeSubzone& get_subzone() const;

    // retorna la subzona dinámica.
    // el valor de retorno es solo de lectura
    const RuntimeSubzone& get_subzone(const SubzoneID& subzone) const;

    // trabaja la tierra del tile de la posición recibida por parámetro
    // pre-condición:
    // * La posición debe ser válida donde es posible cambiar los objetos en ese tile
    // * El tile de esa posicion debe ser tabajable (es decir,
    //   que el tiletype sea el tipo que corresponde)
    // * La zona a la que se le llame el método debe ser de tipo Farm
    void till(const TilePosition& position);

    // retorna un booleano que indica si el tile de la posición recibia por parámetro
    // ya está trabaja o no.
    // * La posición debe ser válida donde es posible cambiar los objetos en ese tile
    // * El tile de esa posicion debe ser tabajable (es decir,
    //   que el tiletype sea el tipo que corresponde = SOIL)
    // * La zona a la que se le llame el método debe ser de tipo Farm
    bool is_tilled(const TilePosition& position);

    // retorna un booleano que indica si el tile de la posición recibida por parámetro
    // hay una planta. Si no la hay o el tile no fue trabajado, retorna false, de lo contrario true
    // pre-condición:
    // * El tile que le corresponde la posición debe ser de tipo SOIL
    bool has_plant(const TilePosition& position) const;

    // setea el contenido en la posición del tile recibido por parámetro.
    // devuelve un booleano si se pudo ubicar o no. Si estaba ubicado por otro
    // devuelve false, de lo contrario true y se lo ubica.
    bool set_tile_content(const TilePosition& position, TileContent&& content);

    // setea el contenido en un tile de la subzona especificada.
    // retorna un booleano sobre si pudo o no setearse.
    bool set_tile_content(const TilePosition& position, const SubzoneID& subzone,
                          TileContent&& content);

    bool remove_tile_content(const TilePosition& position);

    // remueve el contenido del tile
    bool remove_tile_content(const TilePosition& position, const SubzoneID& subzone);

    // retorna la información necesaria para protocolo de lo que hay en el tile dinámicamente
    // internamente llama a get_tiles_info con subzone = 0;
    // aplica los mismos valores de retorno y pre-condiciones
    std::vector<TileRuntimeInfo> get_tiles_info(int current_time_minutes) const;

    // retorna la información necesaria para protocolo de lo que hay en el tile actualmente
    // de la subzona especificada
    // pre-condición: la subzona debe ser una subzona válida
    std::vector<TileRuntimeInfo> get_tiles_info(const SubzoneID& subzone,
                                                int current_time_minutes) const;

    // riega la planta en la posición, subzona y el momento recibido por parámetro.
    // riega la planta solo si es necesario regarla. Si no se necesita regar (porque ya fue regada)
    // no hace nada
    // pre-condición:
    // * El position debe ser una posición válida
    // * Cuando se invoca el método, se debe validar que realmente necesite agua
    void water_plant(const TilePosition& position, int now);

    // retorna un booleano que indica si la planta que reside en la posición
    // recibida por parámetro necesita agua
    // pre-condicion:
    // * El tile correspondiente al position debe tener una planta
    bool needs_water(const TilePosition& position, int now) const;

    // cosecha la planta ubicada en la posición del tile
    // pre-condicion:
    // * debe haber una planta ubicada en la posición que le corresponde al tile
    std::unique_ptr<Crop> harvest(const TilePosition& position, int now, double luck);

    // avanza el día (actualiza las plantas si es que las tiene la zona)
    void advance_day();
};

#endif  // __RUNTIME_ZONE_H__
