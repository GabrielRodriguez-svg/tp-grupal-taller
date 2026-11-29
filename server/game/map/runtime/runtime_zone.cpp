#include "runtime_zone.h"

#include "runtime_subzone.h"


RuntimeZone::RuntimeZone(const ZoneType& type,
                         std::map<SubzoneID, RuntimeSubzone>&& runtime_subzones):
        type(type), runtime_subzones(std::move(runtime_subzones)) {}

ZoneType RuntimeZone::get_type() const { return type; }

const RuntimeSubzone& RuntimeZone::get_subzone() const { return get_subzone(0); }

const RuntimeSubzone& RuntimeZone::get_subzone(const SubzoneID& subzone) const {
    return runtime_subzones.at(subzone);
}


void RuntimeZone::advance_day() {
    for (auto& [id, subzone]: runtime_subzones) {
        auto plants = subzone.get_all_plants();
        for (auto& plant: plants) {
            plant->advance_day();
        }
    }
}
