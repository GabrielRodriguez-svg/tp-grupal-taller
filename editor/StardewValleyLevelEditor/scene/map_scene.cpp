#include "scene/map_scene.h"

#include <QColor>
#include <QImage>
#include <QKeyEvent>
#include <QPainter>
#include <QPen>

#include "catalog/asset_library.h"
#include "core/grid.h"
#include "core/tile_ref.h"
#include "model/sub_zone.h"
#include "tools/area_selection_tool.h"
#include "tools/brush_state.h"

namespace {
bool isFullyTransparent(const QPixmap& pixmap) {
    const QImage image = pixmap.toImage();
    if (!image.hasAlphaChannel()) {
        return false;
    }

    for (int y = 0; y < image.height(); ++y) {
        for (int x = 0; x < image.width(); ++x) {
            if (image.pixelColor(x, y).alpha() != 0) {
                return false;
            }
        }
    }
    return true;
}
}  // namespace

MapScene::MapScene(SubZone& subZone, const AssetLibrary& assets, const BrushState& brushState,
                   QObject* parent):
        QGraphicsScene(parent),
        m_currentLayer(0),
        m_placementPreview(nullptr),
        m_placementPreviewOutline(nullptr),
        m_hasMousePosition(false),
        m_areaSelectionTool(new AreaSelectionTool(this)),
        m_subZone(&subZone),
        m_assets(&assets),
        m_brushState(&brushState) {
    resetTileItems();

    connect(m_brushState, &BrushState::changed, this, &MapScene::handleBrushChanged);

    connect(m_areaSelectionTool, &AreaSelectionTool::areaSelected, this, &MapScene::areaSelected);
    connect(m_areaSelectionTool, &AreaSelectionTool::selectionCancelled, this,
            &MapScene::areaSelectionCancelled);

    int margin = EditorConfig::MARGIN_SIZE * EditorConfig::TILE_SIZE;
    QRectF bounds = mapBounds();

    // Set the scene rectangle to have a margin around the map so we can zoom and pan still seeing
    // out of bound Right now it's: 10 x 16 = 160 pixels margin on each side of the map
    setSceneRect(bounds.adjusted(-margin, -margin, margin, margin));

    m_placementPreview = addPixmap(QPixmap());
    m_placementPreview->setOpacity(0.45);
    m_placementPreview->setZValue(10000);
    m_placementPreview->setAcceptedMouseButtons(
            Qt::NoButton);  // Ignore mouse events for the preview

    m_placementPreviewOutline = new QGraphicsRectItem();
    m_placementPreviewOutline->setZValue(10001);
    m_placementPreviewOutline->setAcceptedMouseButtons(Qt::NoButton);
    m_placementPreviewOutline->setBrush(Qt::NoBrush);  // Transparent fill
    addItem(m_placementPreviewOutline);

    m_placementPreview->hide();
    m_placementPreviewOutline->hide();
}

const SubZone& MapScene::subZone() const { return *m_subZone; }

QRectF MapScene::mapBounds() const {
    return Grid::tileAreaToScene(QRect(QPoint(0, 0), m_subZone->size()));
}

void MapScene::handleBrushChanged() {
    if (m_hasMousePosition) {
        updatePlacementPreview(m_lastMousePosition);
    }
}

void MapScene::setCurrentLayer(int layer) {
    if (layer >= 0 && layer <= EditorConfig::TRIGGER_LAYER) {
        m_currentLayer = layer;
        emit currentLayerChanged(layer);
        if (m_hasMousePosition) {
            updatePlacementPreview(m_lastMousePosition);
        }
    }
}

int MapScene::currentLayer() const { return m_currentLayer; }

void MapScene::clearPlacementPreview() {
    m_hasMousePosition = false;
    m_placementPreview->hide();
    m_placementPreviewOutline->hide();
    m_areaSelectionTool->hidePreview();
}

void MapScene::beginAreaSelection(const QString& label, const QColor& color,
                                  const QSize& requiredSize) {
    m_areaSelectionTool->beginSelection(label, color, requiredSize);
}

void MapScene::cancelAreaSelection() { m_areaSelectionTool->cancelSelection(); }


QGraphicsPixmapItem*& MapScene::tileItemAt(int layer, QPoint tile) {
    return m_tileItems[layer][tile.y()][tile.x()];
}

void MapScene::resetTileItems() {
    const QSize size = m_subZone->size();
    for (int layer = 0; layer < EditorConfig::LAYER_COUNT; ++layer) {
        for (const QVector<QGraphicsPixmapItem*>& row: m_tileItems[layer]) {
            for (QGraphicsPixmapItem* item: row) {
                if (item) {
                    removeItem(item);
                    delete item;
                }
            }
        }
        m_tileItems[layer] = QVector<QVector<QGraphicsPixmapItem*>>(
                size.height(), QVector<QGraphicsPixmapItem*>(size.width(), nullptr));
    }
}

void MapScene::setTileItem(int layer, QPoint tile, const QPixmap& image) {
    clearTileItem(layer, tile);
    QGraphicsPixmapItem* item = addPixmap(image);
    item->setPos(Grid::tileToScene(tile));
    item->setZValue(layer);
    tileItemAt(layer, tile) = item;
}

void MapScene::clearTileItem(int layer, QPoint tile) {
    QGraphicsPixmapItem*& item = tileItemAt(layer, tile);
    if (item) {
        removeItem(item);
        delete item;
        item = nullptr;
    }
}

int MapScene::refreshCells(int layer, const QVector<QPoint>& cells) {
    int unresolvedTileCount = 0;
    for (const QPoint& cell: cells) {
        const TileRef& tile = m_subZone->tileAt(layer, cell);
        if (tile.isEmpty()) {
            clearTileItem(layer, cell);
            continue;
        }

        const QPixmap tileImage = m_assets->tileImage(tile);
        if (tileImage.isNull()) {
            ++unresolvedTileCount;
            clearTileItem(layer, cell);
            continue;
        }
        setTileItem(layer, cell, tileImage);
    }
    return unresolvedTileCount;
}

void MapScene::paintTile(QPointF scenePos) {
    const Brush& brush = m_brushState->brush();
    if (m_currentLayer >= EditorConfig::LAYER_COUNT || brush.type != Brush::Type::Tile) {
        return;
    }

    // The subzone decides if the tile can be painted there (inside the map, not over a prefab)
    const QPoint tile = Grid::sceneToTile(scenePos);
    if (!m_subZone->paintTile(m_currentLayer, tile, brush.tile)) {
        return;
    }

    refreshCells(m_currentLayer, {tile});
    updatePlacementPreview(scenePos);
}

QPoint MapScene::prefabPlacementOrigin(QPointF scenePos) const {
    // Prefabs are anchored at the middle of their bottom row or the leftmost tile of their bottom
    // row if they have an even width
    const QPoint anchor = Grid::sceneToTile(scenePos);
    const Brush& brush = m_brushState->brush();
    if (brush.type != Brush::Type::Prefab) {
        return anchor;
    }
    return QPoint(anchor.x() - (brush.prefab.widthTiles - 1) / 2,
                  anchor.y() - (brush.prefab.heightTiles - 1));
}

QPixmap MapScene::brushPreviewImage() const {
    const Brush& brush = m_brushState->brush();
    switch (brush.type) {
        case Brush::Type::Tile:
            return m_assets->tileImage(brush.tile);
        case Brush::Type::Prefab: {
            const QPixmap spritesheet = m_assets->spritesheet(brush.tilesetId);
            if (spritesheet.isNull()) {
                return QPixmap();
            }
            return spritesheet.copy(
                    Grid::tileAreaToPixels(brush.prefab.sourceX, brush.prefab.sourceY,
                                           brush.prefab.widthTiles, brush.prefab.heightTiles));
        }
        case Brush::Type::None:
            break;
    }
    return QPixmap();
}

void MapScene::updatePlacementPreview(const QPointF scenePos) {
    m_lastMousePosition = scenePos;
    m_hasMousePosition = true;

    const Brush& brush = m_brushState->brush();
    QPixmap previewImage = brushPreviewImage();
    if (m_currentLayer >= EditorConfig::LAYER_COUNT || previewImage.isNull()) {
        m_placementPreview->hide();
        m_placementPreviewOutline->hide();
        return;
    }

    const bool isPrefab = brush.type == Brush::Type::Prefab;
    const QPoint origin = prefabPlacementOrigin(scenePos);
    const QSize size = brush.size();
    const bool valid = isPrefab ? m_subZone->canPlacePrefab(m_currentLayer, QRect(origin, size)) :
                                  m_subZone->canPaintTile(m_currentLayer, origin);

    // Tint in red the cells of the prefab that are already occupied
    if (isPrefab) {
        QPainter previewPainter(&previewImage);
        const QColor blockedTileTint(255, 40, 40, 110);
        for (int x = 0; x < size.width(); ++x) {
            for (int y = 0; y < size.height(); ++y) {
                if (m_subZone->isOccupied(m_currentLayer, origin + QPoint(x, y))) {
                    previewPainter.fillRect(Grid::tileAreaToPixels(x, y), blockedTileTint);
                }
            }
        }
    }

    m_placementPreview->setPixmap(previewImage);
    m_placementPreview->setToolTip(isPrefab ? brush.prefab.name : QString());
    const QPointF originScenePos = Grid::tileToScene(origin);
    m_placementPreview->setPos(originScenePos);
    m_placementPreviewOutline->setRect(Grid::tileAreaToScene(QRect(QPoint(0, 0), size)));
    m_placementPreviewOutline->setPos(originScenePos);
    m_placementPreviewOutline->setPen(QPen(valid ? QColor(80, 230, 100) : QColor(240, 70, 70), 1));
    m_placementPreview->show();
    m_placementPreviewOutline->show();
}

void MapScene::placePrefab(QPointF scenePos) {
    const Brush& brush = m_brushState->brush();
    if (m_currentLayer >= EditorConfig::LAYER_COUNT || brush.type != Brush::Type::Prefab) {
        return;
    }

    const QPoint origin = prefabPlacementOrigin(scenePos);
    if (!m_subZone->placePrefab(m_currentLayer, origin, brush.tilesetId, brush.prefab)) {
        return;
    }

    // TODO: Consider whether we want to allow placing fully transparent tiles as part of a prefab
    // (see isFullyTransparent)

    QVector<QPoint> prefabCells;
    for (int x = 0; x < brush.prefab.widthTiles; ++x) {
        for (int y = 0; y < brush.prefab.heightTiles; ++y) {
            prefabCells.append(origin + QPoint(x, y));
        }
    }
    refreshCells(m_currentLayer, prefabCells);
    updatePlacementPreview(scenePos);
}

void MapScene::eraseTile(QPointF scenePos) {
    if (m_currentLayer >= EditorConfig::LAYER_COUNT) {
        return;
    }

    // Erasing a cell of a prefab erases the whole prefab, so redraw every cell that changed
    const QVector<QPoint> erasedCells =
            m_subZone->erase(m_currentLayer, Grid::sceneToTile(scenePos));
    refreshCells(m_currentLayer, erasedCells);
    updatePlacementPreview(scenePos);
}

void MapScene::mousePressEvent(QGraphicsSceneMouseEvent* event) {
    if (m_areaSelectionTool->handleMousePress(event->scenePos(), event->button())) {
        event->accept();
        return;
    }

    if (m_currentLayer >= EditorConfig::LAYER_COUNT) {
        if (event->button() == Qt::RightButton) {
            const QPoint position = Grid::sceneToTile(event->scenePos());
            if (m_subZone->contains(position)) {
                emit tileRightClicked(position);
            }
        }
        event->accept();
        return;
    }

    if (event->button() == Qt::LeftButton) {
        updatePlacementPreview(event->scenePos());
        if (m_brushState->brush().type == Brush::Type::Prefab) {
            placePrefab(event->scenePos());
        } else {
            paintTile(event->scenePos());
        }
    } else if (event->button() == Qt::RightButton) {
        eraseTile(event->scenePos());
    }
    QGraphicsScene::mousePressEvent(event);
}

void MapScene::mouseMoveEvent(QGraphicsSceneMouseEvent* event) {
    if (m_areaSelectionTool->handleMouseMove(event->scenePos(), event->buttons())) {
        event->accept();
        return;
    }

    updatePlacementPreview(event->scenePos());
    if (event->buttons() & Qt::LeftButton) {
        if (m_brushState->brush().type == Brush::Type::Tile) {
            paintTile(event->scenePos());
        }
    } else if (event->buttons() & Qt::RightButton) {
        eraseTile(event->scenePos());
    }
    QGraphicsScene::mouseMoveEvent(event);
}

void MapScene::mouseReleaseEvent(QGraphicsSceneMouseEvent* event) {
    if (m_areaSelectionTool->handleMouseRelease(event->scenePos(), event->button())) {
        event->accept();
        return;
    }
    QGraphicsScene::mouseReleaseEvent(event);
}

void MapScene::keyPressEvent(QKeyEvent* event) {
    if (m_areaSelectionTool->handleKeyPress(event->key())) {
        event->accept();
        return;
    }
    QGraphicsScene::keyPressEvent(event);
}

/*
QT Docs:
void QGraphicsScene::drawForeground ( QPainter * painter, const QRectF & rect ) [virtual protected]
Draws the foreground of the scene using painter, after the background and all items have been drawn.
Reimplement this function to provide a custom foreground for the scene.

All painting is done in scene coordinates. The rect parameter is the exposed rectangle.
*/

void MapScene::drawForeground(QPainter* painter, const QRectF& rect) {
    QRectF mapRect = mapBounds();
    QRectF gridRect = rect.intersected(mapRect);
    if (gridRect.isEmpty()) {
        return;
    }

    painter->save();
    painter->setClipRect(mapRect);

    // Pencil for grid lines
    QPen pen(QColor(255, 255, 255, 60));
    pen.setWidth(0);
    painter->setPen(pen);

    int left = static_cast<int>(gridRect.left()) -
               (static_cast<int>(gridRect.left()) % EditorConfig::TILE_SIZE);
    int top = static_cast<int>(gridRect.top()) -
              (static_cast<int>(gridRect.top()) % EditorConfig::TILE_SIZE);

    // Vertical lines
    for (int x = left; x <= gridRect.right() && x <= mapRect.right();
         x += EditorConfig::TILE_SIZE) {
        painter->drawLine(x, gridRect.top(), x, gridRect.bottom());
    }

    // Horizontal lines
    for (int y = top; y <= gridRect.bottom() && y <= mapRect.bottom();
         y += EditorConfig::TILE_SIZE) {
        painter->drawLine(gridRect.left(), y, gridRect.right(), y);
    }

    painter->restore();
}

void MapScene::drawBackground(QPainter* painter, const QRectF& rect) {
    QRectF mapRect = mapBounds();
    painter->fillRect(rect,
                      QColor(70, 70, 70));  // Fill the entire background with a dark gray color
    painter->fillRect(rect.intersected(mapRect),
                      Qt::gray);  // Fill the map area with a lighter gray color
}

void MapScene::redrawFromSubZone(int& unresolvedTileCount) {
    resetTileItems();

    const QSize size = m_subZone->size();
    QVector<QPoint> cells;
    cells.reserve(size.width() * size.height());
    for (int y = 0; y < size.height(); ++y) {
        for (int x = 0; x < size.width(); ++x) {
            cells.append(QPoint(x, y));
        }
    }
    for (int layer = 0; layer < EditorConfig::LAYER_COUNT; ++layer) {
        unresolvedTileCount += refreshCells(layer, cells);
    }
}
