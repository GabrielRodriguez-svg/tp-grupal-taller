#include "model/map_validator.h"

#include "core/zone_type.h"
#include "model/map_document.h"
#include "model/map_location.h"
#include "model/sub_zone.h"
#include "model/trigger.h"
#include "model/zone.h"

namespace {
constexpr int DUNGEON_LEVEL_COUNT = 10;

// "Granja - Subzona 1 (3, 4)"
QString locationName(const MapLocation& location) {
    return QString("%1 (%2, %3)")
            .arg(subZoneDisplayName(location.zone, location.subZoneId))
            .arg(location.tile.x())
            .arg(location.tile.y());
}
}  // namespace

MapValidator::MapValidator(const MapDocument& document, const AssetLibrary& assets):
        m_document(document), m_assets(assets) {}

QStringList MapValidator::validateMap(const MapDocument& document, const AssetLibrary& assets) {
    MapValidator validator(document, assets);

    validator.checkZonesHaveSubZones();
    validator.checkDungeonLevels();
    validator.checkTriggerBounces();
    validator.checkTriggersOnSolidCells();

    return validator.m_errors;
}

void MapValidator::checkZonesHaveSubZones() {
    for (const ZoneInfo& info: ALL_ZONES) {
        if (m_document.zone(info.type).subZones().empty()) {
            m_errors.append(QString("%1: no tiene subzonas.").arg(info.displayName));
        }
    }
}

void MapValidator::checkDungeonLevels() {
    const int count = static_cast<int>(m_document.zone(ZoneType::Dungeon).subZones().size());
    if (count != 0 && count != DUNGEON_LEVEL_COUNT) {
        m_errors.append(QString("%1: tiene %2 subzonas y debe tener %3.")
                                .arg(zoneInfo(ZoneType::Dungeon).displayName)
                                .arg(count)
                                .arg(DUNGEON_LEVEL_COUNT));
    }
}

void MapValidator::checkTriggerBounces() {
    for (const Trigger& trigger: m_document.triggers()) {
        if (m_document.triggerFrom(trigger.to)) {
            m_errors.append(
                    QString("%1: el trigger lleva a otro trigger (%2) y el jugador rebotaría.")
                            .arg(locationName(trigger.from), locationName(trigger.to)));
        }
    }
}

void MapValidator::checkTriggersOnSolidCells() {
    auto isSolid = [this](const MapLocation& location) {
        const SubZone* subZone = m_document.zone(location.zone).findSubZone(location.subZoneId);
        return subZone && subZone->isSolid(location.tile, m_assets);
    };

    for (const Trigger& trigger: m_document.triggers()) {
        if (isSolid(trigger.from)) {
            m_errors.append(QString("%1: el trigger está sobre una celda que bloquea.")
                                    .arg(locationName(trigger.from)));
        }
        if (isSolid(trigger.to)) {
            m_errors.append(
                    QString("%1: la llegada del trigger (%2) está sobre una celda que bloquea.")
                            .arg(locationName(trigger.from), locationName(trigger.to)));
        }
    }
}
