#ifndef MAP_SERIALIZER_H
#define MAP_SERIALIZER_H

#include <QHash>
#include <QJsonArray>
#include <QString>
#include <QVector>

#include "catalog/asset_definitions.h"
#include "core/zone_type.h"
#include "model/map_document.h"

class TriggerManager;

// Triggers read from one subzone (they are not part of the model YET)
struct LoadedSubZoneTriggers {
    ZoneType zoneType = ZoneType::Farm;
    int subZoneId = -1;
    QJsonArray triggers;
};

struct LoadedMapData {
    MapDocument document;
    QString mapDirectory;
    QVector<LoadedSubZoneTriggers> triggers;
};

// Reads and writes a map folder: map.json (format_version 2) plus one file per zone
// (format_version 3). Zones without subzones are not saved
namespace MapSerializer {

bool saveMap(const QString& outputDirectory, const MapDocument& document,
             const TriggerManager& triggerManager, QString& errorMessage);

// `prefabs` hash is indexed by prefabKey(). Only if the whole map is valid `outData` is changed
bool loadMap(const QString& mapFilePath, const QHash<QString, PrefabDefinition>& prefabs,
             LoadedMapData& outData, QString& errorMessage);
}  // namespace MapSerializer

#endif  // MAP_SERIALIZER_H
