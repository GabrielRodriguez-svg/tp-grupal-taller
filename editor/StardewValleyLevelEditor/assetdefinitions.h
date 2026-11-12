#ifndef ASSETDEFINITIONS_H
#define ASSETDEFINITIONS_H

#include <QList>
#include <QPixmap>
#include <QString>
#include <QStringList>

// Struct used for defining prefabs in the asset catalog
struct PrefabDefinition {
    QString name;
    int sourceX = 0;
    int sourceY = 0;
    int widthTiles = 0;
    int heightTiles = 0;
    QStringList logicalTileIds;
};

// Struct used for defining spritesheets in the asset catalog
struct SpritesheetDefinition {
    QString name;
    QString imagePath;
    QString logicalId;
    QList<PrefabDefinition> prefabs;
};

// Struct used for displaying spritesheets in the asset browser view
struct SpritesheetViewData {
    QString name;
    QString logicalId;
    QPixmap image;
    QList<PrefabDefinition> prefabs;
};

#endif  // ASSETDEFINITIONS_H
