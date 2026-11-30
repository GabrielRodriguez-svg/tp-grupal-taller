#ifndef BRUSH_H
#define BRUSH_H

#include <QSize>
#include <QString>

#include "catalog/asset_definitions.h"
#include "core/tile_ref.h"

// What the user is painting with: nothing, one tile or a whole prefab
// It's only data (no images) (MapScene are in charge of drawing it through the AssetLibrary)
struct Brush {
    enum class Type { None, Tile, Prefab };

    Type type = Type::None;
    TileRef tile;             // Only used by tile brushes
    QString tilesetId;        // Only used by prefab brushes
    PrefabDefinition prefab;  // Only used by prefab brushes

    static Brush none();
    static Brush ofTile(const TileRef& tile);
    static Brush ofPrefab(const QString& tilesetId, const PrefabDefinition& prefab);

    // Area it covers in tiles: 1x1 for a tile, the prefab size for a prefab (empty if none)
    QSize size() const;
};

#endif  // BRUSH_H
