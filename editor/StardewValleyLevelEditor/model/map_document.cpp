#include "model/map_document.h"

#include <algorithm>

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
