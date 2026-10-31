#include "trigger_target.h"

TriggerTarget::TriggerTarget(const ZoneType& zone, const SubzoneID& subzone, const uint32_t x_pos,
                             const uint32_t y_pos):
        zone(zone), subzone(subzone), pos(x_pos, y_pos) {}

ZoneType TriggerTarget::get_zone() const { return zone; }

SubzoneID TriggerTarget::get_subzone() const { return subzone; }

uint32_t TriggerTarget::get_x() const { return pos.get_x(); }

uint32_t TriggerTarget::get_y() const { return pos.get_y(); }
