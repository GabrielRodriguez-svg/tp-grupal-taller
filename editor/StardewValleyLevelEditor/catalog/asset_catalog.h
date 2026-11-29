#ifndef ASSET_CATALOG_H
#define ASSET_CATALOG_H

#include <QList>
#include <QMap>

#include "catalog/asset_definitions.h"

namespace AssetCatalog {
using TilesetRow = QList<TilesetDefinition>;
using CategoryMap = QMap<QString, QList<TilesetRow>>;

bool loadDefault(CategoryMap& catalog, QString& errorMessage);
}  // namespace AssetCatalog

#endif  // ASSET_CATALOG_H
