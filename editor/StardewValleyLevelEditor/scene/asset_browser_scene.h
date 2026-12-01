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
#include "core/tile_ref.h"

class AssetBrowserScene: public QGraphicsScene {
    Q_OBJECT
public:
    explicit AssetBrowserScene(QObject* parent = nullptr);
    void setTilesetRows(const QList<QList<TilesetViewData>>& tilesetRows);
    // Hides the selection box: nothing is selected until the user clicks a tile or prefab in the
    // asset browser again
    void clearSelection();
signals:
    void tileSelected(const TileRef& tile);
    void prefabSelected(const QString& tilesetId, const PrefabDefinition& prefab);
    void selectionCleared();  // There is nothing to select (no tilesets shown)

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
