#include "tilesetscene.h"

#include <QGraphicsPixmapItem>
#include <QPen>

TilesetScene::TilesetScene(QObject* parent):
        QGraphicsScene(parent), selectedTileX(0), selectedTileY(0), selectionBox(nullptr) {}

void TilesetScene::addSelectionBox() {
    // Red border indicating selection
    selectionBox = new QGraphicsRectItem(0, 0, EditorConfig::TILE_SIZE, EditorConfig::TILE_SIZE);
    QPen redPen(Qt::red);
    redPen.setWidth(2);
    selectionBox->setPen(redPen);

    selectionBox->setZValue(10);
    addItem(selectionBox);
}

void TilesetScene::setSpritesheetRows(
        const QList<QList<QPair<QString, QPixmap>>>& spritesheetRows) {
    clear();
    selectionBox = nullptr;
    m_spritesheets.clear();
    selectedTileX = 0;
    selectedTileY = 0;

    constexpr int horizontalGap = 0;
    constexpr int verticalGap = 0;
    int rowY = 0;

    for (const QList<QPair<QString, QPixmap>>& row: spritesheetRows) {
        int nextX = 0;
        int rowHeight = 0;
        bool hasValidSpritesheet = false;

        for (const QPair<QString, QPixmap>& spritesheet: row) {
            if (spritesheet.second.isNull() ||
                spritesheet.second.width() < EditorConfig::TILE_SIZE ||
                spritesheet.second.height() < EditorConfig::TILE_SIZE) {
                continue;
            }

            hasValidSpritesheet = true;
            QRectF bounds(nextX, rowY, spritesheet.second.width(), spritesheet.second.height());
            QGraphicsPixmapItem* image = addPixmap(spritesheet.second);
            image->setPos(bounds.topLeft());
            image->setToolTip(spritesheet.first);
            m_spritesheets.append({spritesheet.second, spritesheet.first, bounds});

            nextX += spritesheet.second.width() + horizontalGap;
            rowHeight = qMax(rowHeight, spritesheet.second.height());
        }

        if (hasValidSpritesheet) {
            rowY += rowHeight + verticalGap;
        }
    }

    if (m_spritesheets.isEmpty()) {
        setSceneRect(QRectF());
        emit tileSelected(QPixmap(), -1, -1, QString());
        return;
    }

    setSceneRect(itemsBoundingRect());
    addSelectionBox();
    selectTile(0, 0, 0);
}

void TilesetScene::mousePressEvent(QGraphicsSceneMouseEvent* event) {
    QPointF clickPos = event->scenePos();

    if (selectionBox) {
        for (int i = 0; i < m_spritesheets.size(); ++i) {
            Spritesheet& spritesheet = m_spritesheets[i];
            if (spritesheet.bounds.contains(clickPos)) {
                int tileX = static_cast<int>(clickPos.x() - spritesheet.bounds.x()) /
                            EditorConfig::TILE_SIZE;
                int tileY = static_cast<int>(clickPos.y() - spritesheet.bounds.y()) /
                            EditorConfig::TILE_SIZE;
                selectTile(i, tileX, tileY);
                break;
            }
        }
    }

    QGraphicsScene::mousePressEvent(event);
}

void TilesetScene::selectTile(int spritesheetIndex, int tileX, int tileY) {
    Spritesheet& spritesheet = m_spritesheets[spritesheetIndex];
    selectedTileX = tileX;
    selectedTileY = tileY;

    QPointF tilePosition(spritesheet.bounds.x() + selectedTileX * EditorConfig::TILE_SIZE,
                         spritesheet.bounds.y() + selectedTileY * EditorConfig::TILE_SIZE);
    selectionBox->setPos(tilePosition);

    QPixmap tile = spritesheet.image.copy(selectedTileX * EditorConfig::TILE_SIZE,
                                          selectedTileY * EditorConfig::TILE_SIZE,
                                          EditorConfig::TILE_SIZE, EditorConfig::TILE_SIZE);
    emit tileSelected(tile, selectedTileX, selectedTileY, spritesheet.name);
}
