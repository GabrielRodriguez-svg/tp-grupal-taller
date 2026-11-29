#ifndef ASSET_BROWSER_SCENE_H
#define ASSET_BROWSER_SCENE_H

#include <QGraphicsRectItem>
#include <QGraphicsScene>
#include <QGraphicsSceneMouseEvent>
#include <QList>
#include <QPair>
#include <QPixmap>
#include <QString>

#include "catalog/asset_definitions.h"
#include "core/editor_config.h"

class AssetBrowserScene: public QGraphicsScene {
    Q_OBJECT
public:
    explicit AssetBrowserScene(QObject* parent = nullptr);
    void setTilesetRows(const QList<QList<TilesetViewData>>& tilesetRows);
signals:
    void tileSelected(QPixmap tileImage, int srcX, int srcY, QString tilesetId);
    void prefabSelected(QPixmap image, int sourceX, int sourceY, int widthTiles, int heightTiles,
                        QString tilesetId, QString prefabId, QString prefabName);

protected:
    void mousePressEvent(QGraphicsSceneMouseEvent* event) override;

private:
    struct TilesetItem {
        TilesetViewData data;
        QRectF bounds;
    };

    QList<TilesetItem> m_tilesets;
    int selectedTileX;
    int selectedTileY;
    QGraphicsRectItem* selectionBox;
    void addSelectionBox();
    void selectTile(int tilesetIndex, int tileX, int tileY);
    void selectPrefab(int tilesetIndex, const PrefabDefinition& prefab);
};

#endif  // ASSET_BROWSER_SCENE_H
