#ifndef MAP_DOCUMENT_H
#define MAP_DOCUMENT_H

#include <QString>
#include <vector>

#include "core/zone_type.h"
#include "model/zone.h"

// The whole map being edited: its name and one Zone for every entry of ALL_ZONES (from
// editor_config)
class MapDocument {
public:
    MapDocument();

    const QString& name() const;
    void setName(const QString& name);

    Zone& zone(ZoneType type);
    const Zone& zone(ZoneType type) const;

private:
    QString m_name;
    std::vector<Zone> m_zones;  // Same order as ALL_ZONES (from editor_config)
};

#endif  // MAP_DOCUMENT_H
