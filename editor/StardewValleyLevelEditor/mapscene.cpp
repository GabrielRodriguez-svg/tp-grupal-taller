#include "mapscene.h"


MapScene::MapScene(QObject* parent): QGraphicsScene{parent}, tileSize{50} {
    setSceneRect(0, 0, 50 * tileSize, 50 * tileSize);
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
