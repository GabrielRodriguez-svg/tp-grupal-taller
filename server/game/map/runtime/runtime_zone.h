#ifndef __RUNTIME_ZONE_H__
#define __RUNTIME_ZONE_H__

#include <cstdint>
#include <map>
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
    // No recibe la subzona; es el método que se utiliza para la mayoria de zonas menos mazmorra
    // pre-condición:
    // * La posición debe ser válida donde es posible cambiar los objestos en ese tile
    // * El tile de esa posicion debe ser tabajable (es decir,
    //   que el tiletype sea el tipo que corresponde)
    bool till(const TilePosition& position);

    // trabaja la tierra del tile de la posición recibida por parámetro
    // pre-condición:
    // * La posición debe ser válida donde es posible cambiar los objestos en ese tile
    // * El tile de esa posicion debe ser tabajable (es decir,
    //   que el tiletype sea el tipo que corresponde)
    bool till(const TilePosition& position, const SubzoneID& subzone);

    bool set_tile_content(const TilePosition& position, TileContent&& content);

    bool set_tile_content(const TilePosition& position, const SubzoneID& subzone,
                          TileContent&& content);

    bool remove_tile_content(const TilePosition& position);

    // remueve el contenido del tile
    bool remove_tile_content(const TilePosition& position, const SubzoneID& subzone);

    // retorna la información necesaria para protocolo de lo que hay en el tile dinámicamente
    // internamente llama a get_tiles_info con subzone = 0;
    // aplica los mismos valores de retorno y pre-condiciones
    std::vector<TileRuntimeInfo> get_tiles_info() const;

    // retorna la información necesaria para protocolo de lo que hay en el tile actualmente
    // de la subzona especificada
    // pre-condición: la subzona debe ser una subzona válida
    std::vector<TileRuntimeInfo> get_tiles_info(const SubzoneID& subzone) const;

    // riega la planta en la posicón, subzone y el momento recibido por parámetro
    // internamente llama al método water_plant, con subzone = 0
    // Los mismos retornos y pre-condiciones aplican para éste método
    bool water_plant(const TilePosition& position, int now);

    // riega la planta en la posición, subzona y el momento recibido por parámetro.
    // retorna false si en la misma posición de la subzona no hay una planta o si ya estaba regada
    // retorna true si se logró regar en el mismo momento.
    // pre-condición:
    // * El position debe ser una posición válida
    // * El subzone debe ser una subzona válida
    bool water_plant(const TilePosition& position, const SubzoneID& subzone, int now);

    // avanza el día (actualiza las plantas si es que las tiene la zona)
    void advance_day();
};

#endif  // __RUNTIME_ZONE_H__
