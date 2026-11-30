#ifndef __RUNTIME_MAP_H__
#define __RUNTIME_MAP_H__

#include <cstdint>
#include <map>
#include <tuple>
#include <utility>
#include <vector>

#include "../../../../common/map/zone_type.h"
#include "common/constants.h"

#include "runtime_subzone.h"
#include "runtime_zone.h"

class RuntimeMap {
private:
    // tiene cargado en memoria la vida de cada zona
    std::map<ZoneType, RuntimeZone> runtime_zones;

    RuntimeSubzone& subzone(const ZoneType& zone, const SubzoneID& subzone);

    const RuntimeSubzone& subzone(const ZoneType& zone, const SubzoneID& subzone) const;

public:
    explicit RuntimeMap(std::map<ZoneType, RuntimeZone>&& runtime_zones);

    // // retorna la zona dinámica en base al tipo
    // // el retorno es de carácter de lecto-escritura
    RuntimeZone& get_zone(const ZoneType& zone);

    // // retorna la zona dinámica en base al tipo
    // // el retorno es de carácter de lectura
    const RuntimeZone& get_zone(const ZoneType& zone) const;
    bool has_zone(const ZoneType& zone) const;

    RuntimeSubzone& farm();

    RuntimeSubzone& house();

    RuntimeSubzone& community_center();

    RuntimeSubzone& village();

    RuntimeSubzone& dungeon(const uint8_t level);

    const RuntimeSubzone& farm() const;

    const RuntimeSubzone& house() const;

    const RuntimeSubzone& community_center() const;

    const RuntimeSubzone& village() const;

    const RuntimeSubzone& dungeon(const uint8_t level) const;


    // avanza el día en todo el mapa del juego
    // (actualiza todos los objetos que requieran actualziarse)
    std::vector<std::tuple<ZoneType, SubzoneID, TileRuntimeInfo>> advance_day();
};

#endif  // __RUNTIME_MAP_H__
