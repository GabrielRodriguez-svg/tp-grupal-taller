#ifndef ASSET_DEFINITIONS_H
#define ASSET_DEFINITIONS_H

#include <QList>
#include <QPixmap>
#include <QString>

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
    int tileSize = 0;
    int columns = 0;
    int rows = 0;
    QList<PrefabDefinition> prefabs;
};

// Struct used for displaying tilesets in the asset browser view
struct TilesetViewData {
    QString id;
    QString type;
    QString name;
    QPixmap image;
    QList<PrefabDefinition> prefabs;
};

#endif  // ASSET_DEFINITIONS_H
