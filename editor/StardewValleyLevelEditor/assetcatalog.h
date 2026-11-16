#ifndef ASSETCATALOG_H
#define ASSETCATALOG_H

#include <QList>
#include <QMap>

#include "assetdefinitions.h"

namespace AssetCatalog {
using SpritesheetRow = QList<SpritesheetDefinition>;
using CategoryMap = QMap<QString, QList<SpritesheetRow>>;

CategoryMap createDefault();
}  // namespace AssetCatalog

#endif  // ASSETCATALOG_H
