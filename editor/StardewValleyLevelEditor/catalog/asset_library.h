#ifndef ASSET_LIBRARY_H
#define ASSET_LIBRARY_H

#include <QHash>
#include <QPixmap>
#include <QString>

#include "catalog/asset_definitions.h"
#include "core/tile_ref.h"

// Every asset the editor can use (tilesets, their spritesheets and prefabs), loaded once from the
// manifest and indexed so tiles and prefabs can be looked up by id
class AssetLibrary {
public:
    // Reads the tileset manifest (see TilesetManifest::load)
    bool loadDefault(QString& errorMessage);

    // Tilesets grouped by category and row (like in the asset browser)
    const CategoryMap& categories() const;

    // Null pixmap if there is no tileset with that id
    QPixmap spritesheet(const QString& tilesetId) const;
    // nullptr if the tileset has no prefab with that id
    const PrefabDefinition* prefab(const QString& tilesetId, const QString& prefabId) const;
    // Image of one tile (cut from its spritesheet the first time it is asked for: cached)
    // Null pixmap if the reference is empty or unknown tileset
    QPixmap tileImage(const TileRef& tile) const;
    // True if the tile blocks movement. False if the reference is empty or the tileset is unknown
    bool isSolid(const TileRef& tile) const;

private:
    CategoryMap m_categories;
    QHash<QString, TilesetDefinition> m_tilesets;  // Tileset id -> tileset
    QHash<QString, PrefabDefinition> m_prefabs;    // prefabKey() -> prefab
    mutable QHash<QString, QPixmap> m_tileImages;  // TileRef::toString() -> image (cache)
};

#endif  // ASSET_LIBRARY_H
