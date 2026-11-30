#include "trigger_target.h"

#include <cstdint>
#include <utility>

#include "common/constants.h"
#include "common/map/zone_type.h"
#include "server/game/map/tile_position.h"

TriggerTarget::TriggerTarget(const ZoneType& zone, const SubzoneID& subzone,
                             TilePosition&& position):
        zone(zone), subzone(subzone), pos(std::move(position)) {}

ZoneType TriggerTarget::get_zone() const { return zone; }

SubzoneID TriggerTarget::get_subzone() const { return subzone; }

uint16_t TriggerTarget::get_x() const { return pos.get_x(); }

uint16_t TriggerTarget::get_y() const { return pos.get_y(); }
