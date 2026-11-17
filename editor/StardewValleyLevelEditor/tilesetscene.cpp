#include "tilesetscene.h"

#include <QGraphicsPixmapItem>
#include <QPen>

namespace {
bool containsScenePoint(const QRectF& bounds, const QPointF& point) {
    return point.x() >= bounds.left() && point.x() < bounds.right() && point.y() >= bounds.top() &&
           point.y() < bounds.bottom();
}
}  // namespace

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

void TilesetScene::setSpritesheetRows(const QList<QList<SpritesheetViewData>>& spritesheetRows) {
    clear();
    selectionBox = nullptr;
    m_spritesheets.clear();
    selectedTileX = 0;
    selectedTileY = 0;

    constexpr int horizontalGap = 0;
    constexpr int verticalGap = 0;
    int rowY = 0;

    for (const QList<SpritesheetViewData>& row: spritesheetRows) {
        int nextX = 0;
        int rowHeight = 0;
        bool hasValidSpritesheet = false;

        for (const SpritesheetViewData& spritesheet: row) {
            if (spritesheet.image.isNull() || spritesheet.image.width() < EditorConfig::TILE_SIZE ||
                spritesheet.image.height() < EditorConfig::TILE_SIZE) {
                continue;
            }

            hasValidSpritesheet = true;
            QRectF bounds(nextX, rowY, spritesheet.image.width(), spritesheet.image.height());
            QGraphicsPixmapItem* image = addPixmap(spritesheet.image);
            image->setPos(bounds.topLeft());
            image->setToolTip(spritesheet.name);
            m_spritesheets.append({spritesheet, bounds});

            nextX += spritesheet.image.width() + horizontalGap;
            rowHeight = qMax(rowHeight, spritesheet.image.height());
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
    if (event->button() != Qt::LeftButton) {
        QGraphicsScene::mousePressEvent(event);
        return;
    }

    QPointF clickPos = event->scenePos();

    if (selectionBox) {
        for (int i = 0; i < m_spritesheets.size(); ++i) {
            Spritesheet& spritesheet = m_spritesheets[i];
            if (!containsScenePoint(spritesheet.bounds, clickPos)) {
                continue;
            }

            for (PrefabDefinition& prefab: spritesheet.data.prefabs) {
                QRectF prefabBounds(
                        spritesheet.bounds.x() + prefab.sourceX * EditorConfig::TILE_SIZE,
                        spritesheet.bounds.y() + prefab.sourceY * EditorConfig::TILE_SIZE,
                        prefab.widthTiles * EditorConfig::TILE_SIZE,
                        prefab.heightTiles * EditorConfig::TILE_SIZE);
                if (containsScenePoint(prefabBounds, clickPos)) {
                    selectPrefab(i, prefab);
                    event->accept();
                    return;
                }
            }

            int tileX = static_cast<int>(clickPos.x() - spritesheet.bounds.x()) /
                        EditorConfig::TILE_SIZE;
            int tileY = static_cast<int>(clickPos.y() - spritesheet.bounds.y()) /
                        EditorConfig::TILE_SIZE;
            selectTile(i, tileX, tileY);
            event->accept();
            return;
        }
    }

    event->accept();
}

void TilesetScene::selectTile(int spritesheetIndex, int tileX, int tileY) {
    Spritesheet& spritesheet = m_spritesheets[spritesheetIndex];
    selectedTileX = tileX;
    selectedTileY = tileY;
    selectionBox->setRect(0, 0, EditorConfig::TILE_SIZE, EditorConfig::TILE_SIZE);

    QPointF tilePosition(spritesheet.bounds.x() + selectedTileX * EditorConfig::TILE_SIZE,
                         spritesheet.bounds.y() + selectedTileY * EditorConfig::TILE_SIZE);
    selectionBox->setPos(tilePosition);

    QPixmap tile = spritesheet.data.image.copy(selectedTileX * EditorConfig::TILE_SIZE,
                                               selectedTileY * EditorConfig::TILE_SIZE,
                                               EditorConfig::TILE_SIZE, EditorConfig::TILE_SIZE);
    emit tileSelected(tile, selectedTileX, selectedTileY, spritesheet.data.name);
}

void TilesetScene::selectPrefab(int spritesheetIndex, const PrefabDefinition& prefab) {
    Spritesheet& spritesheet = m_spritesheets[spritesheetIndex];
    selectionBox->setRect(0, 0, prefab.widthTiles * EditorConfig::TILE_SIZE,
                          prefab.heightTiles * EditorConfig::TILE_SIZE);

    int sourcePixelX = prefab.sourceX * EditorConfig::TILE_SIZE;
    int sourcePixelY = prefab.sourceY * EditorConfig::TILE_SIZE;
    selectionBox->setPos(spritesheet.bounds.x() + sourcePixelX,
                         spritesheet.bounds.y() + sourcePixelY);

    QPixmap prefabImage = spritesheet.data.image.copy(sourcePixelX, sourcePixelY,
                                                      prefab.widthTiles * EditorConfig::TILE_SIZE,
                                                      prefab.heightTiles * EditorConfig::TILE_SIZE);

    emit prefabSelected(prefabImage, prefab.sourceX, prefab.sourceY, prefab.widthTiles,
                        prefab.heightTiles, spritesheet.data.logicalId, spritesheet.data.name,
                        prefab.name, prefab.logicalTileIds);
}
