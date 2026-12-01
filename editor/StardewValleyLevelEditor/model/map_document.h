#ifndef MAP_DOCUMENT_H
#define MAP_DOCUMENT_H

#include <QSize>
#include <QString>
#include <QVector>
#include <optional>
#include <vector>

#include "core/zone_type.h"
#include "model/trigger.h"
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

    // Removes the subzone and every trigger that starts or ends in it (False if the subzone doesn't
    // exist)
    bool removeSubZone(ZoneType type, int id);
    // Resizes the subzone (False if the subzone doesn't exist or the size isn't valid)
    bool resizeSubZone(ZoneType type, int id, QSize size);

    // Triggers of the whole map. Each one connects two subzones, so the map keeps them (not the
    // subzones)
    const QVector<Trigger>& triggers() const;
    // Trigger that starts at `location` (nullptr if none)
    const Trigger* triggerFrom(const MapLocation& location) const;
    // Adds the trigger if both ends are tiles of existing subzones and `from` is not the start of
    // another trigger (Returns false otherwise)
    bool addTrigger(const Trigger& trigger);
    // Removes the trigger that starts at `location`, or else one that arrives there
    // Returns the removed trigger (nullopt if no trigger starts nor ends there)
    std::optional<Trigger> removeTriggerAt(const MapLocation& location);

private:
    // `location` is a tile inside an existing subzone
    bool isExistingTile(const MapLocation& location) const;

    QString m_name;
    std::vector<Zone> m_zones;  // Same order as ALL_ZONES (from editor_config)
    QVector<Trigger> m_triggers;
};

#endif  // MAP_DOCUMENT_H
