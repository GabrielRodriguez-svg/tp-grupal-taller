#ifndef __RUNTIME_ZONE_H__
#define __RUNTIME_ZONE_H__

#include <cstdint>
#include <map>
#include <memory>
#include <utility>
#include <variant>
#include <vector>

#include "../../../../common/map/zone_type.h"
#include "common/map/tile_info.h"
#include "server/game/map/tile_position.h"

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
    RuntimeSubzone& get_subzone();
    const RuntimeSubzone& get_subzone() const;

    // retorna la subzona dinámica.
    // el valor de retorno es solo de lectura
    RuntimeSubzone& get_subzone(const SubzoneID& subzone);
    const RuntimeSubzone& get_subzone(const SubzoneID& subzone) const;

    // avanza el día (actualiza las plantas si es que las tiene la zona)
    std::vector<std::pair<SubzoneID, TileRuntimeInfo>> advance_day();
};

#endif  // __RUNTIME_ZONE_H__
