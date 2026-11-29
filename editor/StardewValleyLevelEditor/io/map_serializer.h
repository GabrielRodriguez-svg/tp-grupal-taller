#ifndef MAP_SERIALIZER_H
#define MAP_SERIALIZER_H

#include <QJsonArray>
#include <QString>
#include <QVector>

#include "catalog/asset_catalog.h"

class MapScene;
class QObject;
class TriggerManager;

struct MapZoneSpec {
    QString name;
    int type = -1;
    QString fileName;
};

struct LoadedSubZoneData {
    int id = -1;
    MapScene* scene = nullptr;
    QJsonArray triggers;
};

struct LoadedZoneData {
    int type = -1;
    QString fileName;
    QVector<LoadedSubZoneData> subZones;
};

struct LoadedMapData {
    QString mapName;
    QString mapDirectory;
    QVector<LoadedZoneData> zones;
    int unresolvedTileCount = 0;
};

namespace MapSerializer {
bool saveMap(const QString& outputDirectory, const QString& mapName,
             const QVector<MapZoneSpec>& zoneSpecs,
             const QVector<QVector<QPair<int, MapScene*>>>& zoneSubZones,
             const TriggerManager* triggerManager, QString& errorMessage);

bool loadMap(const QString& mapFilePath, const QVector<MapZoneSpec>& expectedZones,
             const AssetCatalog::CategoryMap& assetCatalog, QObject* sceneParent,
             LoadedMapData& outData, QString& errorMessage);
}  // namespace MapSerializer

#endif  // MAP_SERIALIZER_H
