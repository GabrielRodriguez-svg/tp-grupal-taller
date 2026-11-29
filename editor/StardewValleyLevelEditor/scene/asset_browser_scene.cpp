#include "scene/asset_browser_scene.h"

#include <QGraphicsPixmapItem>
#include <QPen>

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
    selectionBox = new QGraphicsRectItem(0, 0, EditorConfig::TILE_SIZE, EditorConfig::TILE_SIZE);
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
                QRectF prefabBounds(tileset.bounds.x() + prefab.sourceX * EditorConfig::TILE_SIZE,
                                    tileset.bounds.y() + prefab.sourceY * EditorConfig::TILE_SIZE,
                                    prefab.widthTiles * EditorConfig::TILE_SIZE,
                                    prefab.heightTiles * EditorConfig::TILE_SIZE);
                if (containsScenePoint(prefabBounds, clickPos)) {
                    selectPrefab(i, prefab);
                    event->accept();
                    return;
                }
            }

            int tileX =
                    static_cast<int>(clickPos.x() - tileset.bounds.x()) / EditorConfig::TILE_SIZE;
            int tileY =
                    static_cast<int>(clickPos.y() - tileset.bounds.y()) / EditorConfig::TILE_SIZE;
            selectTile(i, tileX, tileY);
            event->accept();
            return;
        }
    }

    event->accept();
}

void AssetBrowserScene::selectTile(int tilesetIndex, int tileX, int tileY) {
    TilesetItem& tileset = m_tilesets[tilesetIndex];
    selectedTileX = tileX;
    selectedTileY = tileY;
    selectionBox->setRect(0, 0, EditorConfig::TILE_SIZE, EditorConfig::TILE_SIZE);

    QPointF tilePosition(tileset.bounds.x() + selectedTileX * EditorConfig::TILE_SIZE,
                         tileset.bounds.y() + selectedTileY * EditorConfig::TILE_SIZE);
    selectionBox->setPos(tilePosition);

    QPixmap tile = tileset.data.image.copy(selectedTileX * EditorConfig::TILE_SIZE,
                                           selectedTileY * EditorConfig::TILE_SIZE,
                                           EditorConfig::TILE_SIZE, EditorConfig::TILE_SIZE);
    emit tileSelected(tile, selectedTileX, selectedTileY, tileset.data.id);
}

void AssetBrowserScene::selectPrefab(int tilesetIndex, const PrefabDefinition& prefab) {
    TilesetItem& tileset = m_tilesets[tilesetIndex];
    selectionBox->setRect(0, 0, prefab.widthTiles * EditorConfig::TILE_SIZE,
                          prefab.heightTiles * EditorConfig::TILE_SIZE);

    int sourcePixelX = prefab.sourceX * EditorConfig::TILE_SIZE;
    int sourcePixelY = prefab.sourceY * EditorConfig::TILE_SIZE;
    selectionBox->setPos(tileset.bounds.x() + sourcePixelX, tileset.bounds.y() + sourcePixelY);

    QPixmap prefabImage = tileset.data.image.copy(sourcePixelX, sourcePixelY,
                                                  prefab.widthTiles * EditorConfig::TILE_SIZE,
                                                  prefab.heightTiles * EditorConfig::TILE_SIZE);

    emit prefabSelected(prefabImage, prefab.sourceX, prefab.sourceY, prefab.widthTiles,
                        prefab.heightTiles, tileset.data.id, prefab.id, prefab.name);
}
