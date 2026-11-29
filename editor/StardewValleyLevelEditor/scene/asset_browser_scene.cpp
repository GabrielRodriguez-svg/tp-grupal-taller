#include "scene/asset_browser_scene.h"

#include <QGraphicsPixmapItem>
#include <QPen>

#include "core/grid.h"

namespace {
bool containsScenePoint(const QRectF& bounds, const QPointF& point) {
    return point.x() >= bounds.left() && point.x() < bounds.right() && point.y() >= bounds.top() &&
           point.y() < bounds.bottom();
}
}  // namespace

AssetBrowserScene::AssetBrowserScene(QObject* parent):
        QGraphicsScene(parent), selectedTileX(0), selectedTileY(0), selectionBox(nullptr) {}

void AssetBrowserScene::addSelectionBox() {
    // Red border indicating selection
    selectionBox = new QGraphicsRectItem(Grid::tileAreaToScene(QRect(0, 0, 1, 1)));
    QPen redPen(Qt::red);
    redPen.setWidth(2);
    selectionBox->setPen(redPen);

    selectionBox->setZValue(10);
    addItem(selectionBox);
}

void AssetBrowserScene::setTilesetRows(const QList<QList<TilesetViewData>>& tilesetRows) {
    clear();
    selectionBox = nullptr;
    m_tilesets.clear();
    selectedTileX = 0;
    selectedTileY = 0;

    constexpr int horizontalGap = 0;
    constexpr int verticalGap = 0;
    int rowY = 0;

    for (const QList<TilesetViewData>& row: tilesetRows) {
        int nextX = 0;
        int rowHeight = 0;
        bool hasValidTileset = false;

        for (const TilesetViewData& tileset: row) {
            if (tileset.image.isNull() || tileset.image.width() < EditorConfig::TILE_SIZE ||
                tileset.image.height() < EditorConfig::TILE_SIZE) {
                continue;
            }

            hasValidTileset = true;
            QRectF bounds(nextX, rowY, tileset.image.width(), tileset.image.height());
            QGraphicsPixmapItem* image = addPixmap(tileset.image);
            image->setPos(bounds.topLeft());
            image->setToolTip(tileset.name);
            m_tilesets.append({tileset, bounds});

            nextX += tileset.image.width() + horizontalGap;
            rowHeight = qMax(rowHeight, tileset.image.height());
        }

        if (hasValidTileset) {
            rowY += rowHeight + verticalGap;
        }
    }

    if (m_tilesets.isEmpty()) {
        setSceneRect(QRectF());
        emit tileSelected(QPixmap(), -1, -1, QString());
        return;
    }

    setSceneRect(itemsBoundingRect());
    addSelectionBox();
    selectTile(0, 0, 0);
}

void AssetBrowserScene::mousePressEvent(QGraphicsSceneMouseEvent* event) {
    if (event->button() != Qt::LeftButton) {
        QGraphicsScene::mousePressEvent(event);
        return;
    }

    QPointF clickPos = event->scenePos();

    if (selectionBox) {
        for (int i = 0; i < m_tilesets.size(); ++i) {
            TilesetItem& tileset = m_tilesets[i];
            if (!containsScenePoint(tileset.bounds, clickPos)) {
                continue;
            }

            for (PrefabDefinition& prefab: tileset.data.prefabs) {
                const QRectF prefabBounds =
                        Grid::tileAreaToScene(QRect(prefab.sourceX, prefab.sourceY,
                                                    prefab.widthTiles, prefab.heightTiles))
                                .translated(tileset.bounds.topLeft());
                if (containsScenePoint(prefabBounds, clickPos)) {
                    selectPrefab(i, prefab);
                    event->accept();
                    return;
                }
            }

            const QPoint tile = Grid::sceneToTile(clickPos - tileset.bounds.topLeft());
            selectTile(i, tile.x(), tile.y());
            event->accept();
            return;
        }
    }

    event->accept();
}

void AssetBrowserScene::selectTile(int tilesetIndex, int selectedTileX, int selectedTileY) {
    TilesetItem& tileset = m_tilesets[tilesetIndex];
    selectionBox->setRect(Grid::tileAreaToScene(QRect(0, 0, 1, 1)));
    selectionBox->setPos(tileset.bounds.topLeft() +
                         Grid::tileToScene(QPoint(selectedTileX, selectedTileY)));

    // !!
    QPixmap tile = tileset.data.image.copy(Grid::tileAreaToPixels(selectedTileX, selectedTileY));
    emit tileSelected(tile, selectedTileX, selectedTileY, tileset.data.id);
}

void AssetBrowserScene::selectPrefab(int tilesetIndex, const PrefabDefinition& prefab) {
    TilesetItem& tileset = m_tilesets[tilesetIndex];
    const QRect sourcePixels = Grid::tileAreaToPixels(prefab.sourceX, prefab.sourceY,
                                                      prefab.widthTiles, prefab.heightTiles);
    selectionBox->setRect(0, 0, sourcePixels.width(), sourcePixels.height());
    selectionBox->setPos(tileset.bounds.topLeft() + sourcePixels.topLeft());

    QPixmap prefabImage = tileset.data.image.copy(sourcePixels);

    emit prefabSelected(prefabImage, prefab.sourceX, prefab.sourceY, prefab.widthTiles,
                        prefab.heightTiles, tileset.data.id, prefab.id, prefab.name);
}
