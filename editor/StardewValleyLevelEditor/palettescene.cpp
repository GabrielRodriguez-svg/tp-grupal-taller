#include "palettescene.h"

#include <QPen>

PaletteScene::PaletteScene(QObject* parent):
        QGraphicsScene(parent), tileSize(16), selectedTileX(0), selectedTileY(0) {
    // Red border indicating selection
    selectionBox = new QGraphicsRectItem(0, 0, tileSize, tileSize);
    QPen redPen(Qt::red);
    redPen.setWidth(2);
    selectionBox->setPen(redPen);

    selectionBox->setZValue(10);
    addItem(selectionBox);
}

void PaletteScene::setSpritesheet(const QPixmap& pixmap) {
    m_spritesheet = pixmap;
    addPixmap(m_spritesheet);
    setSceneRect(m_spritesheet.rect());
}

void PaletteScene::mousePressEvent(QGraphicsSceneMouseEvent* event) {
    QPointF clickPos = event->scenePos();

    if (clickPos.x() >= 0 && clickPos.x() < width() && clickPos.y() >= 0 &&
        clickPos.y() < height()) {
        selectedTileX = static_cast<int>(clickPos.x()) / tileSize;
        selectedTileY = static_cast<int>(clickPos.y()) / tileSize;

        selectionBox->setPos(selectedTileX * tileSize, selectedTileY * tileSize);
        QPixmap croppedTile = m_spritesheet.copy(selectedTileX * tileSize, selectedTileY * tileSize,
                                                 tileSize, tileSize);

        emit tileSelected(croppedTile, selectedTileX, selectedTileY, "ground_01_16x16.png");
    }

    QGraphicsScene::mousePressEvent(event);
}
