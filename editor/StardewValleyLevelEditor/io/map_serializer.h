#ifndef MAP_SERIALIZER_H
#define MAP_SERIALIZER_H

#include <QString>

#include "catalog/asset_library.h"
#include "model/map_document.h"

struct LoadedMapData {
    MapDocument document;
    QString mapDirectory;
};

// Reads and writes a map folder: map.json (format_version 2) plus one file per zone
// (format_version 5). Zones without subzones are not saved
namespace MapSerializer {

bool saveMap(const QString& outputDirectory, const MapDocument& document,
             const AssetLibrary& assets, QString& errorMessage);

// Prefabs are looked up in `assets`. Every trigger has to be valid for MapDocument::addTrigger
// (a trigger to a zone that is not in the map is accepted though, mostly because of the house
// zone). Only if the whole map is valid `outData` is changed
bool loadMap(const QString& mapFilePath, const AssetLibrary& assets, LoadedMapData& outData,
             QString& errorMessage);
}  // namespace MapSerializer

#endif  // MAP_SERIALIZER_H
