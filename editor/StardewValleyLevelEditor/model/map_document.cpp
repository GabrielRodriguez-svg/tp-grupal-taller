#include "model/map_document.h"

#include <algorithm>
#include <iterator>

#include "core/editor_config.h"
#include "model/sub_zone.h"

MapDocument::MapDocument() {
    m_zones.reserve(ALL_ZONES.size());
    for (const ZoneInfo& info: ALL_ZONES) {
        m_zones.emplace_back(info.type);
    }
}

const QString& MapDocument::name() const { return m_name; }

void MapDocument::setName(const QString& name) { m_name = name; }

Zone& MapDocument::zone(ZoneType type) {
    return const_cast<Zone&>(static_cast<const MapDocument*>(this)->zone(type));
}

const Zone& MapDocument::zone(ZoneType type) const {
    return *std::find_if(m_zones.begin(), m_zones.end(),
                         [type](const Zone& zone) { return zone.type() == type; });
}

bool MapDocument::removeSubZone(ZoneType type, int id) {
    if (!zone(type).removeSubZone(id)) {
        return false;
    }

    const auto isInRemovedSubZone = [type, id](const MapLocation& location) {
        return location.zone == type && location.subZoneId == id;
    };
    m_triggers.removeIf([&isInRemovedSubZone](const Trigger& trigger) {
        return isInRemovedSubZone(trigger.from) || isInRemovedSubZone(trigger.to);
    });

    // The subzones after the removed one moved down by one, so their triggers do too
    for (Trigger& trigger: m_triggers) {
        for (MapLocation* location: {&trigger.from, &trigger.to}) {
            if (location->zone == type && location->subZoneId > id) {
                --location->subZoneId;
            }
        }
    }
    return true;
}

bool MapDocument::resizeSubZone(ZoneType type, int id, QSize size) {
    SubZone* subZone = zone(type).findSubZone(id);
    if (!subZone || !EditorConfig::isValidSubZoneSize(size)) {
        return false;
    }
    subZone->resize(size);

    const auto isLeftOutside = [type, id, subZone](const MapLocation& location) {
        return location.zone == type && location.subZoneId == id &&
               !subZone->contains(location.tile);
    };
    m_triggers.removeIf([&isLeftOutside](const Trigger& trigger) {
        return isLeftOutside(trigger.from) || isLeftOutside(trigger.to);
    });
    return true;
}

const QVector<Trigger>& MapDocument::triggers() const { return m_triggers; }

const Trigger* MapDocument::triggerFrom(const MapLocation& location) const {
    const auto it =
            std::find_if(m_triggers.cbegin(), m_triggers.cend(),
                         [&location](const Trigger& trigger) { return trigger.from == location; });
    return it == m_triggers.cend() ? nullptr : &*it;
}

bool MapDocument::addTrigger(const Trigger& trigger) {
    const SubZone* source = zone(trigger.from.zone).findSubZone(trigger.from.subZoneId);
    if (!source || !source->contains(trigger.from.tile) || triggerFrom(trigger.from) ||
        !isValidTarget(trigger.to)) {
        return false;
    }
    m_triggers.append(trigger);
    return true;
}

std::optional<Trigger> MapDocument::removeTriggerAt(const MapLocation& location) {
    // The one that starts there has priority (there can only be one), else the last one arriving
    auto starts =
            std::find_if(m_triggers.begin(), m_triggers.end(),
                         [&location](const Trigger& trigger) { return trigger.from == location; });
    if (starts != m_triggers.end()) {
        const Trigger removed = *starts;
        m_triggers.erase(starts);
        return removed;
    }
    auto arrives =
            std::find_if(m_triggers.rbegin(), m_triggers.rend(),
                         [&location](const Trigger& trigger) { return trigger.to == location; });
    if (arrives != m_triggers.rend()) {
        const Trigger removed = *arrives;
        m_triggers.erase(std::next(arrives).base());
        return removed;
    }
    return std::nullopt;
}

bool MapDocument::isValidTarget(const MapLocation& location) const {
    const Zone& targetZone = zone(location.zone);
    if (targetZone.subZones().empty()) {
        return location.subZoneId >= 1 && location.tile.x() >= 0 && location.tile.y() >= 0;
    }
    const SubZone* target = targetZone.findSubZone(location.subZoneId);
    return target && target->contains(location.tile);
}
