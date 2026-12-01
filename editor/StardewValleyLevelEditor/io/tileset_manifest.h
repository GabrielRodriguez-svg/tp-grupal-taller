#ifndef TILESET_MANIFEST_H
#define TILESET_MANIFEST_H

#include <QString>

#include "catalog/asset_definitions.h"

// Reads the tileset manifest (common/tilesets.json): every tileset, its spritesheet and its
// prefabs, validated and grouped by editor category and display row
namespace TilesetManifest {
bool load(CategoryMap& categories, QString& errorMessage);
}  // namespace TilesetManifest

#endif  // TILESET_MANIFEST_H
