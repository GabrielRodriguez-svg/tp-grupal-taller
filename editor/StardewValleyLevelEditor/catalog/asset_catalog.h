#ifndef ASSET_CATALOG_H
#define ASSET_CATALOG_H

#include <QHash>
#include <QList>
#include <QMap>
#include <QPixmap>
#include <QString>

#include "catalog/asset_definitions.h"

namespace AssetCatalog {
using TilesetRow = QList<TilesetDefinition>;  // A row of different tilesets (images)
using CategoryMap = QMap<QString, QList<TilesetRow>>;

bool loadDefault(CategoryMap& catalog, QString& errorMessage);

// Image of every tile of every tileset, indexed by TileRef::toString()
QHash<QString, QPixmap> buildTileImageLookup(const CategoryMap& catalog);
// Every prefab of every tileset, indexed by prefabKey()
QHash<QString, PrefabDefinition> buildPrefabLookup(const CategoryMap& catalog);
}  // namespace AssetCatalog

#endif  // ASSET_CATALOG_H
