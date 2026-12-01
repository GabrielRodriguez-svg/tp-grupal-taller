#ifndef ASSET_DEFINITIONS_H
#define ASSET_DEFINITIONS_H

#include <QList>
#include <QMap>
#include <QPixmap>
#include <QString>
#include <QVector>

// Struct used for defining prefabs in the asset catalog
struct PrefabDefinition {
    QString id;
    QString name;
    int sourceX = 0;
    int sourceY = 0;
    int widthTiles = 0;
    int heightTiles = 0;
};

// Unique key of a prefab across all tilesets: "tilesetId/prefabId"
inline QString prefabKey(const QString& tilesetId, const QString& prefabId) {
    return QString("%1/%2").arg(tilesetId, prefabId);
}

// Struct used for defining tilesets in the asset catalog
struct TilesetDefinition {
    QString id;
    QString type;
    QString name;
    QString imagePath;
    QPixmap image;  // The tileset image, loaded once when reading the manifest
    int tileSize = 0;
    int columns = 0;
    int rows = 0;
    QList<PrefabDefinition> prefabs;
    // Whether each tile of the spritesheet blocks movement, indexed [y][x]
    QVector<QVector<bool>> solidTiles;
};

// Tilesets shown together in one row of the asset browser
using TilesetRow = QList<TilesetDefinition>;
// Editor category name -> its rows of tilesets
using CategoryMap = QMap<QString, QList<TilesetRow>>;

// Struct used for displaying tilesets in the asset browser view
struct TilesetViewData {
    QString id;
    QString type;
    QString name;
    QPixmap image;
    QList<PrefabDefinition> prefabs;
};

#endif  // ASSET_DEFINITIONS_H
