#ifndef __RUNTIME_MAP_H__
#define __RUNTIME_MAP_H__

#include <map>
#include <utility>

#include "../../../../common/map/zone_type.h"

#include "runtime_subzone.h"
#include "runtime_zone.h"

class RuntimeMap {
private:
    // tiene cargado en memoria la vida de cada zona
    std::map<ZoneType, RuntimeZone> runtime_zones;

public:
    explicit RuntimeMap(std::map<ZoneType, RuntimeZone>&& runtime_zones);

    // retorna la zona dinámica en base al tipo
    // el retorno es de carácter de lecto-escritura
    RuntimeZone& get_zone(const ZoneType& zone);

    // retorna la zona dinámica en base al tipo
    // el retorno es de carácter de lectura
    const RuntimeZone& get_zone(const ZoneType& zone) const;

    // avanza el día en todo el mapa del juego
    // (actualiza todos los objetos que requieran actualziarse)
    void advance_day();
};

#endif  // __RUNTIME_MAP_H__
