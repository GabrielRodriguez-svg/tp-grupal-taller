#include "palettescene.h"

#include <QPen>

PaletteScene::PaletteScene(QObject* parent):
        QGraphicsScene(parent), selectedTileX(0), selectedTileY(0) {
    addSelectionBox();
}

void PaletteScene::addSelectionBox(){
    // Red border indicating selection
    selectionBox = new QGraphicsRectItem(0, 0, EditorConfig::TILE_SIZE, EditorConfig::TILE_SIZE);
    QPen redPen(Qt::red);
    redPen.setWidth(2);
    selectionBox->setPen(redPen);

    selectionBox->setZValue(10);
    addItem(selectionBox);
}

void PaletteScene::setSpritesheet(const QPixmap& pixmap, const QString& spriteSheetName) {
    clear();
    m_spritesheet = pixmap;
    m_currentSpriteSheetName = spriteSheetName;
    addPixmap(m_spritesheet);
    setSceneRect(m_spritesheet.rect());
    addSelectionBox();
}

void PaletteScene::mousePressEvent(QGraphicsSceneMouseEvent* event) {
    QPointF clickPos = event->scenePos();

    if (clickPos.x() >= 0 && clickPos.x() < width() && clickPos.y() >= 0 &&
        clickPos.y() < height()) {
        selectedTileX = static_cast<int>(clickPos.x()) / EditorConfig::TILE_SIZE;
        selectedTileY = static_cast<int>(clickPos.y()) / EditorConfig::TILE_SIZE;

        selectionBox->setPos(selectedTileX * EditorConfig::TILE_SIZE,
                             selectedTileY * EditorConfig::TILE_SIZE);
        QPixmap croppedTile = m_spritesheet.copy(selectedTileX * EditorConfig::TILE_SIZE,
                                                 selectedTileY * EditorConfig::TILE_SIZE,
                                                 EditorConfig::TILE_SIZE, EditorConfig::TILE_SIZE);

        emit tileSelected(croppedTile, selectedTileX, selectedTileY, m_currentSpriteSheetName);
    }

    QGraphicsScene::mousePressEvent(event);
}
