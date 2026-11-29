#ifndef SUB_ZONE_JSON_H
#define SUB_ZONE_JSON_H

#include <QJsonObject>
#include <QSize>
#include <QString>

#include "catalog/asset_library.h"
#include "model/sub_zone.h"

// Conversion between a SubZone and its JSON object inside a zone file (v3):
// {subzone, layers[{type, tiles[][]}], prefabPlacements[{tilesetId, prefabId, layer, x, y}]}
// Triggers are not part of the subzone (yet), the serializer adds them
namespace SubZoneJson {
QJsonObject toJson(const SubZone& subZone);

// Reads the layers and prefab placements of `subZoneObject` into `outSubZone`.
// `dataSize` is the width and height of the tile data (it has to fit inside the subzone).
// The prefabs placed on it are looked up in `assets`.
// Only if the whole object is valid `outSubZone` is changed (returning true)
bool fromJson(const QJsonObject& subZoneObject, QSize dataSize, const AssetLibrary& assets,
              SubZone& outSubZone, QString& errorMessage);
}  // namespace SubZoneJson

#endif  // SUB_ZONE_JSON_H
