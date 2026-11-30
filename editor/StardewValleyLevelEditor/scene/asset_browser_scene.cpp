#include "scene/asset_browser_scene.h"

#include <QColor>
#include <QGraphicsPixmapItem>
#include <QImage>
#include <QPen>

#include "core/grid.h"

namespace {
const QColor SELECTION_COLOR(Qt::red);
constexpr int SELECTION_WIDTH = 2;
constexpr qreal SELECTION_Z_VALUE = 10;  // Above the tilesets

bool containsScenePoint(const QRectF& bounds, const QPointF& point) {
    return point.x() >= bounds.left() && point.x() < bounds.right() && point.y() >= bounds.top() &&
           point.y() < bounds.bottom();
}

// True if every pixel of the tile is fully transparent (nothing drawn on it)
bool isTileEmpty(const QPixmap& image, QPoint tile) {
    if (!image.hasAlphaChannel()) {
        return false;
    }
    // QPixmap is made for drawing and can't be read pixel by pixel, so we use QImage.
    // copy() only the selected tile from the tileset (a new 16x16 pixmap), so just those pixels are
    // converted
    const QImage pixels = image.copy(Grid::tileAreaToPixels(tile.x(), tile.y(), 1, 1)).toImage();
    for (int y = 0; y < pixels.height(); ++y) {
        for (int x = 0; x < pixels.width(); ++x) {
            if (qAlpha(pixels.pixel(x, y)) != 0) {
                return false;
            }
        }
    }
    return true;
}
}  // namespace

AssetBrowserScene::AssetBrowserScene(QObject* parent):
        QGraphicsScene(parent), selectedTileX(0), selectedTileY(0), selectionBox(nullptr) {}

void AssetBrowserScene::addSelectionBox() {
    // Border around the selected tile or prefab
    selectionBox = new QGraphicsRectItem(Grid::tileAreaToScene(QRect(0, 0, 1, 1)));
    selectionBox->setPen(QPen(SELECTION_COLOR, SELECTION_WIDTH));
    selectionBox->setZValue(SELECTION_Z_VALUE);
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
        emit selectionCleared();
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
            if (!isTileEmpty(tileset.data.image, tile)) {
                selectTile(i, tile.x(), tile.y());
            }
            event->accept();
            return;
        }
    }

    event->accept();
}

void AssetBrowserScene::clearSelection() {
    if (selectionBox) {
        selectionBox->hide();
    }
}

void AssetBrowserScene::selectTile(int tilesetIndex, int selectedTileX, int selectedTileY) {
    TilesetItem& tileset = m_tilesets[tilesetIndex];
    selectionBox->setRect(Grid::tileAreaToScene(QRect(0, 0, 1, 1)));
    selectionBox->setPos(tileset.bounds.topLeft() +
                         Grid::tileToScene(QPoint(selectedTileX, selectedTileY)));
    selectionBox->show();

    emit tileSelected(TileRef{tileset.data.id, selectedTileX, selectedTileY});
}

void AssetBrowserScene::selectPrefab(int tilesetIndex, const PrefabDefinition& prefab) {
    TilesetItem& tileset = m_tilesets[tilesetIndex];
    const QRect sourcePixels = Grid::tileAreaToPixels(prefab.sourceX, prefab.sourceY,
                                                      prefab.widthTiles, prefab.heightTiles);
    selectionBox->setRect(0, 0, sourcePixels.width(), sourcePixels.height());
    selectionBox->setPos(tileset.bounds.topLeft() + sourcePixels.topLeft());
    selectionBox->show();

    emit prefabSelected(tileset.data.id, prefab);
}
