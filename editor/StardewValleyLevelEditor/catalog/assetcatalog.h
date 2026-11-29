#ifndef ASSETCATALOG_H
#define ASSETCATALOG_H

#include <QList>
#include <QMap>

#include "catalog/assetdefinitions.h"

namespace AssetCatalog {
using TilesetRow = QList<TilesetDefinition>;
using CategoryMap = QMap<QString, QList<TilesetRow>>;

bool loadDefault(CategoryMap& catalog, QString& errorMessage);
}  // namespace AssetCatalog

#endif  // ASSETCATALOG_H
