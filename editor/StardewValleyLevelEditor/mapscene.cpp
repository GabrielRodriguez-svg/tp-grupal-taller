#include "mapscene.h"


MapScene::MapScene(QObject* parent): QGraphicsScene{parent}, tileSize{16}, currentLayer{0} {
    setSceneRect(0, 0, 50 * tileSize, 50 * tileSize);

    // Empty null tile initialization
    for (int layer = 0; layer < 3; layer++) {
        for (int x = 0; x < 50; x++) {
            for (int y = 0; y < 50; y++) {
                m_tiles[layer][x][y] = nullptr;
            }
        }
    }
}

void MapScene::setCurrentBrush(QPixmap brush) { currentBrush = brush; }

void MapScene::setCurrentLayer(int layer) {
    if (layer >= 0 && layer < 3) {
        currentLayer = layer;
    }
}

bool MapScene::checkGridBounds(int& gridX, int& gridY) {
    if (gridX < 0 || gridX >= 50 || gridY < 0 || gridY >= 50)
        return false;
    return true;
}

void MapScene::replaceTileIfExists(int gridX, int gridY) {
    if (m_tiles[currentLayer][gridX][gridY] != nullptr) {
        removeItem(m_tiles[currentLayer][gridX][gridY]);
        delete m_tiles[currentLayer][gridX][gridY];
        m_tiles[currentLayer][gridX][gridY] = nullptr;
    }
}

void MapScene::paintTile(QPointF scenePos) {
    if (currentBrush.isNull())
        return;

    int gridX = static_cast<int>(scenePos.x()) / tileSize;
    int gridY = static_cast<int>(scenePos.y()) / tileSize;

    if (!checkGridBounds(gridX, gridY))
        return;

    // Replace existing tile if present
    replaceTileIfExists(gridX, gridY);

    // Create a new tile at the grid position
    QGraphicsPixmapItem* newTile = new QGraphicsPixmapItem(currentBrush);

    newTile->setPos(gridX * tileSize, gridY * tileSize);
    newTile->setZValue(currentLayer);

    addItem(newTile);
    m_tiles[currentLayer][gridX][gridY] = newTile;
}

void MapScene::eraseTile(QPointF scenePos) {
    int gridX = static_cast<int>(scenePos.x()) / tileSize;
    int gridY = static_cast<int>(scenePos.y()) / tileSize;

    if (!checkGridBounds(gridX, gridY))
        return;

    replaceTileIfExists(gridX, gridY);
}

void MapScene::mousePressEvent(QGraphicsSceneMouseEvent* event) {
    if (event->button() == Qt::LeftButton) {
        paintTile(event->scenePos());
    } else if (event->button() == Qt::RightButton) {
        eraseTile(event->scenePos());
    }
    QGraphicsScene::mousePressEvent(event);
}

void MapScene::mouseMoveEvent(QGraphicsSceneMouseEvent* event) {
    if (event->buttons() & Qt::LeftButton) {
        paintTile(event->scenePos());
    } else if (event->buttons() & Qt::RightButton) {
        eraseTile(event->scenePos());
    }
    QGraphicsScene::mouseMoveEvent(event);
}

void MapScene::drawForeground(QPainter* painter, const QRectF& rect) {
    // Pencil for grid lines
    QPen pen(QColor(255, 255, 255, 60));
    pen.setWidth(0);
    painter->setPen(pen);

    int left = int(rect.left()) - (int(rect.left()) % tileSize);
    int top = int(rect.top()) - (int(rect.top()) % tileSize);

    // Vertical lines
    for (int x = left; x < rect.right(); x += tileSize) {
        painter->drawLine(x, rect.top(), x, rect.bottom());
    }

    // Horizontal lines
    for (int y = top; y < rect.bottom(); y += tileSize) {
        painter->drawLine(rect.left(), y, rect.right(), y);
    }
}

void MapScene::drawBackground(QPainter* painter, const QRectF& rect) {
    painter->fillRect(rect, Qt::gray);
}
