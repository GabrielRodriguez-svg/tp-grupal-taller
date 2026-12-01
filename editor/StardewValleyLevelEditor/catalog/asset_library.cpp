#include "catalog/asset_library.h"

#include <QList>
#include <QRect>

#include "io/tileset_manifest.h"

bool AssetLibrary::loadDefault(QString& errorMessage) {
    CategoryMap categories;
    if (!TilesetManifest::load(categories, errorMessage)) {
        return false;
    }

    QHash<QString, TilesetDefinition> tilesets;
    QHash<QString, PrefabDefinition> prefabs;
    for (const QList<TilesetRow>& rows: categories) {
        for (const TilesetRow& row: rows) {
            for (const TilesetDefinition& definition: row) {
                tilesets.insert(definition.id, definition);
                for (const PrefabDefinition& prefab: definition.prefabs) {
                    prefabs.insert(prefabKey(definition.id, prefab.id), prefab);
                }
            }
        }
    }

    m_categories = categories;
    m_tilesets = tilesets;
    m_prefabs = prefabs;
    m_tileImages.clear();
    return true;
}

const CategoryMap& AssetLibrary::categories() const { return m_categories; }

QPixmap AssetLibrary::spritesheet(const QString& tilesetId) const {
    const auto it = m_tilesets.constFind(tilesetId);
    return it == m_tilesets.constEnd() ? QPixmap() : it->image;
}

const PrefabDefinition* AssetLibrary::prefab(const QString& tilesetId,
                                             const QString& prefabId) const {
    const auto it = m_prefabs.constFind(prefabKey(tilesetId, prefabId));
    return it == m_prefabs.constEnd() ? nullptr : &it.value();
}

QPixmap AssetLibrary::tileImage(const TileRef& tile) const {
    const QString key = tile.toString();
    const auto cached = m_tileImages.constFind(key);
    if (cached != m_tileImages.constEnd()) {
        return cached.value();
    }

    const auto tileset = m_tilesets.constFind(tile.tilesetId);
    if (tile.isEmpty() || tileset == m_tilesets.constEnd() || tile.x < 0 || tile.y < 0 ||
        tile.x >= tileset->columns || tile.y >= tileset->rows) {
        return QPixmap();
    }

    const int size = tileset->tileSize;
    const QPixmap image = tileset->image.copy(QRect(tile.x * size, tile.y * size, size, size));
    m_tileImages.insert(key, image);
    return image;
}

bool AssetLibrary::isSolid(const TileRef& tile) const {
    const auto tileset = m_tilesets.constFind(tile.tilesetId);
    if (tile.isEmpty() || tileset == m_tilesets.constEnd() || tile.x < 0 || tile.y < 0 ||
        tile.x >= tileset->columns || tile.y >= tileset->rows) {
        return false;
    }
    return tileset->solidTiles[tile.y][tile.x];
}
