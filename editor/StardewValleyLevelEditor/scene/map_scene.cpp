#include "scene/map_scene.h"

#include <QColor>
#include <QGraphicsView>
#include <QKeyEvent>
#include <QPainter>
#include <QPen>

#include "catalog/asset_library.h"
#include "core/grid.h"
#include "core/tile_ref.h"
#include "model/sub_zone.h"
#include "tools/brush_state.h"

namespace {
const QColor GRID_LINE_COLOR(255, 255, 255, 60);
const QColor OUTSIDE_MAP_COLOR(70, 70, 70);
const QColor MAP_AREA_COLOR(Qt::gray);
const QColor COLLISION_COLOR(255, 0, 0, 90);
}  // namespace

MapScene::MapScene(SubZone& subZone, const AssetLibrary& assets, const BrushState& brushState,
                   QObject* parent):
        QGraphicsScene(parent),
        m_currentLayer(0),
        m_subZone(&subZone),
        m_assets(&assets),
        m_paintTool(*this, subZone, assets, brushState),
        m_triggerTool(*this, subZone),
        m_isHovering(false) {
    resetTileItems();
    updateSceneRect();

    // A new brush changes the preview under the mouse
    connect(&brushState, &BrushState::changed, this, &MapScene::refreshActiveTool);
}

const SubZone& MapScene::subZone() const { return *m_subZone; }

void MapScene::applySubZoneSize() {
    // The previews may be over cells that don't exist anymore
    m_paintTool.deactivate();
    m_triggerTool.deactivate();

    redrawFromSubZone();
    updateSceneRect();
    update();  // Background and grid depend on the size
    refreshActiveTool();
}

void MapScene::updateSceneRect() {
    // A margin around the map so we can zoom and pan still seeing out of bounds. Right now it's:
    // 10 x 16 = 160 pixels on each side of the map
    const int margin = EditorConfig::MARGIN_SIZE * EditorConfig::TILE_SIZE;
    setSceneRect(mapBounds().adjusted(-margin, -margin, margin, margin));
}

QRectF MapScene::mapBounds() const {
    return Grid::tileAreaToScene(QRect(QPoint(0, 0), m_subZone->size()));
}

int MapScene::currentLayer() const { return m_currentLayer; }

void MapScene::setCollisionsVisible(bool visible) {
    m_collisionsVisible = visible;
    // The tint is not an item, so the views must repaint it themselves
    for (QGraphicsView* view: views()) {
        view->viewport()->update();
    }
}

void MapScene::setCurrentLayer(int layer) {
    if (layer < 0 || layer > EditorConfig::TRIGGER_LAYER) {
        return;
    }

    MapTool* previousTool = activeTool();
    m_currentLayer = layer;
    if (previousTool != activeTool()) {
        previousTool->deactivate();
    }
    emit currentLayerChanged(layer);
    refreshActiveTool();
}

MapTool* MapScene::activeTool() {
    if (m_currentLayer == EditorConfig::TRIGGER_LAYER) {
        return &m_triggerTool;
    }
    return &m_paintTool;
}

void MapScene::refreshActiveTool() {
    if (m_isHovering) {
        activeTool()->mouseMove(m_hoverTile, Qt::NoButton);
    }
}

void MapScene::hoverAt(QPointF scenePos) {
    m_hoverTile = Grid::sceneToTile(scenePos);
    m_isHovering = true;
    activeTool()->mouseMove(m_hoverTile, Qt::NoButton);
}

void MapScene::hoverLeft() {
    m_isHovering = false;
    activeTool()->deactivate();
}

void MapScene::mousePressEvent(QGraphicsSceneMouseEvent* event) {
    m_hoverTile = Grid::sceneToTile(event->scenePos());
    m_isHovering = true;
    activeTool()->mousePress(m_hoverTile, event->button());
    event->accept();
}

void MapScene::mouseMoveEvent(QGraphicsSceneMouseEvent* event) {
    m_hoverTile = Grid::sceneToTile(event->scenePos());
    m_isHovering = true;
    activeTool()->mouseMove(m_hoverTile, event->buttons());
    QGraphicsScene::mouseMoveEvent(event);
}

bool MapScene::handleKey(int key) { return activeTool()->keyPress(key); }

void MapScene::keyPressEvent(QKeyEvent* event) {
    if (handleKey(event->key())) {
        event->accept();
        return;
    }
    QGraphicsScene::keyPressEvent(event);
}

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

    // Draw collisions (not as items)
    if (m_collisionsVisible) {
        const QSize size = m_subZone->size();
        const QPoint first = Grid::clamp(size, Grid::sceneToTile(gridRect.topLeft()));
        const QPoint last = Grid::clamp(size, Grid::sceneToTile(gridRect.bottomRight()));
        for (int y = first.y(); y <= last.y(); ++y) {
            for (int x = first.x(); x <= last.x(); ++x) {
                if (m_subZone->isSolid(QPoint(x, y), *m_assets)) {
                    painter->fillRect(Grid::tileAreaToScene(QRect(x, y, 1, 1)), COLLISION_COLOR);
                }
            }
        }
    }

    // Pencil for grid lines
    QPen pen(GRID_LINE_COLOR);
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
    painter->fillRect(rect, OUTSIDE_MAP_COLOR);
    painter->fillRect(rect.intersected(mapBounds()), MAP_AREA_COLOR);
}

int MapScene::redrawFromSubZone() {
    resetTileItems();

    const QSize size = m_subZone->size();
    QVector<QPoint> cells;
    cells.reserve(size.width() * size.height());
    for (int y = 0; y < size.height(); ++y) {
        for (int x = 0; x < size.width(); ++x) {
            cells.append(QPoint(x, y));
        }
    }
    int unresolvedTileCount = 0;
    for (int layer = 0; layer < EditorConfig::LAYER_COUNT; ++layer) {
        unresolvedTileCount += refreshCells(layer, cells);
    }
    return unresolvedTileCount;
}
