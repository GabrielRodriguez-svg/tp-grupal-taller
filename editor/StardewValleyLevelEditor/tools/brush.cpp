#include "tools/brush.h"

Brush Brush::none() { return Brush{}; }

Brush Brush::ofTile(const TileRef& tile) {
    Brush brush;
    brush.type = tile.isEmpty() ? Type::None : Type::Tile;
    brush.tile = tile;
    return brush;
}

Brush Brush::ofPrefab(const QString& tilesetId, const PrefabDefinition& prefab) {
    Brush brush;
    brush.type = prefab.id.isEmpty() ? Type::None : Type::Prefab;
    brush.tilesetId = tilesetId;
    brush.prefab = prefab;
    return brush;
}

QSize Brush::size() const {
    switch (type) {
        case Type::Tile:
            return QSize(1, 1);
        case Type::Prefab:
            return QSize(prefab.widthTiles, prefab.heightTiles);
        case Type::None:
            break;
    }
    return QSize();
}
