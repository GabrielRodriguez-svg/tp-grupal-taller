#include "ui/map_view.h"

#include <QEvent>
#include <QMouseEvent>
#include <QScrollBar>
#include <QWheelEvent>

#include "core/editor_config.h"
#include "scene/map_scene.h"

MapView::MapView(QWidget* parent):
        QGraphicsView(parent),
        m_zoomPercent(qRound(EditorConfig::UI_ZOOM * 100)),
        m_pendingWheelDelta(0),
        m_isPanning(false) {
    setAlignment(Qt::AlignCenter);
    // The zoom keeps its own anchor (see setZoomPercent), so the view must not move the scene
    setTransformationAnchor(QGraphicsView::NoAnchor);
    setResizeAnchor(QGraphicsView::AnchorViewCenter);  // Keep the map centered when resizing

    setMouseTracking(true);
    viewport()->setMouseTracking(true);
}

int MapView::zoomPercent() const { return m_zoomPercent; }

void MapView::setZoomPercent(int zoomPercent, QPoint anchor) {
    m_zoomPercent = qBound(MIN_ZOOM_PERCENT, zoomPercent, MAX_ZOOM_PERCENT);

    const QPointF anchorScenePosition = mapToScene(anchor);
    const double scale = m_zoomPercent / 100.0;
    resetTransform();
    this->scale(scale, scale);

    centerOn(anchorScenePosition - QPointF(anchor - viewportCenter()) / scale);
    emit zoomChanged(m_zoomPercent);
}

void MapView::setZoomPercent(int zoomPercent) { setZoomPercent(zoomPercent, viewportCenter()); }

void MapView::zoomBy(int steps) { setZoomPercent(m_zoomPercent + steps * ZOOM_STEP_PERCENT); }

void MapView::centerOnMap() {
    centerOn(EditorConfig::MAP_WIDTH * EditorConfig::TILE_SIZE / 2.0,
             EditorConfig::MAP_HEIGHT * EditorConfig::TILE_SIZE / 2.0);
}

void MapView::wheelEvent(QWheelEvent* event) {
    // The wheel zooms (it doesn't scroll), anchored where the mouse is
    m_pendingWheelDelta += event->angleDelta().y();
    const int steps = m_pendingWheelDelta / WHEEL_STEP_DELTA;
    m_pendingWheelDelta %= WHEEL_STEP_DELTA;
    if (steps != 0) {
        setZoomPercent(m_zoomPercent + steps * ZOOM_STEP_PERCENT, event->position().toPoint());
    }
    event->accept();
}

void MapView::mousePressEvent(QMouseEvent* event) {
    const bool canScroll = horizontalScrollBar()->maximum() > horizontalScrollBar()->minimum() ||
                           verticalScrollBar()->maximum() > verticalScrollBar()->minimum();
    if (event->button() == Qt::MiddleButton && canScroll) {
        m_isPanning = true;
        m_lastPanPosition = event->position().toPoint();
        viewport()->setCursor(Qt::ClosedHandCursor);
        event->accept();
        return;
    }
    QGraphicsView::mousePressEvent(event);  // Other clicks go to the scene (to edit the map)
}

void MapView::mouseMoveEvent(QMouseEvent* event) {
    if (!m_isPanning) {
        QGraphicsView::mouseMoveEvent(event);
        return;
    }

    const QPoint position = event->position().toPoint();
    const QPoint movement = position - m_lastPanPosition;
    horizontalScrollBar()->setValue(horizontalScrollBar()->value() - movement.x());
    verticalScrollBar()->setValue(verticalScrollBar()->value() - movement.y());
    m_lastPanPosition = position;

    // The scene doesn't get this move, so its preview is moved here
    if (MapScene* scene = mapScene()) {
        scene->hoverAt(mapToScene(position));
    }
    event->accept();
}

void MapView::mouseReleaseEvent(QMouseEvent* event) {
    if (m_isPanning && event->button() == Qt::MiddleButton) {
        m_isPanning = false;
        viewport()->unsetCursor();
        event->accept();
        return;
    }
    QGraphicsView::mouseReleaseEvent(event);
}

bool MapView::viewportEvent(QEvent* event) {
    // The mouse left the map: the active tool hides its preview
    if (event->type() == QEvent::Leave) {
        if (MapScene* scene = mapScene()) {
            scene->hoverLeft();
        }
    }
    return QGraphicsView::viewportEvent(event);
}

MapScene* MapView::mapScene() const { return qobject_cast<MapScene*>(scene()); }

QPoint MapView::viewportCenter() const { return viewport()->rect().center(); }
