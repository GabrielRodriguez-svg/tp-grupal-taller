#ifndef MAP_SERIALIZER_H
#define MAP_SERIALIZER_H

#include <QJsonArray>
#include <QString>
#include <QVector>

#include "catalog/asset_catalog.h"
#include "core/zone_type.h"
#include "model/map_document.h"

class MapScene;
class QObject;
class TriggerManager;

struct LoadedSubZoneData {
    int id = -1;
    MapScene* scene = nullptr;
    QJsonArray triggers;
};

struct LoadedZoneData {
    ZoneType type = ZoneType::Farm;
    QString fileName;
    QVector<LoadedSubZoneData> subZones;
};

struct LoadedMapData {
    MapDocument document;  // The scenes in `zones` draw the subzones of this document
    QString mapDirectory;
    QVector<LoadedZoneData> zones;
    int unresolvedTileCount = 0;
};

namespace MapSerializer {
// zoneTypes[i] is the zone with zoneSubZones[i] subzones
bool saveMap(const QString& outputDirectory, const QString& mapName,
             const QVector<ZoneType>& zoneTypes,
             const QVector<QVector<QPair<int, MapScene*>>>& zoneSubZones,
             const TriggerManager* triggerManager, QString& errorMessage);

bool loadMap(const QString& mapFilePath, const AssetCatalog::CategoryMap& assetCatalog,
             QObject* sceneParent, LoadedMapData& outData, QString& errorMessage);
}  // namespace MapSerializer

#endif  // MAP_SERIALIZER_H
