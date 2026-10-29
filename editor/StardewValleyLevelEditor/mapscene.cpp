#include "mapscene.h"


MapScene::MapScene(QObject* parent):
        QGraphicsScene(parent), currentLayer(0), currentBrushSrcX(-1), currentBrushSrcY(-1) {
    setSceneRect(0, 0, EditorConfig::MAP_WIDTH * EditorConfig::TILE_SIZE,
                 EditorConfig::MAP_HEIGHT * EditorConfig::TILE_SIZE);
}

void MapScene::setCurrentBrush(const QPixmap& brush, const int srcX, const int srcY,
                               const QString& spriteSheetName) {
    currentBrush = brush;
    currentBrushSrcX = srcX;
    currentBrushSrcY = srcY;
    currentBrushSpriteSheetName = spriteSheetName;
}

void MapScene::setCurrentLayer(int layer) {
    if (layer >= 0 && layer < EditorConfig::LAYER_COUNT) {
        currentLayer = layer;
    }
}


bool MapScene::checkGridBounds(const int& gridX, const int& gridY) {
    if (gridX < 0 || gridX >= EditorConfig::MAP_WIDTH || gridY < 0 ||
        gridY >= EditorConfig::MAP_HEIGHT)
        return false;
    return true;
}

void MapScene::replaceTileIfExists(int gridX, int gridY) {
    if (m_tiles[currentLayer][gridX][gridY].visualItem != nullptr) {
        removeItem(m_tiles[currentLayer][gridX][gridY].visualItem);
        delete m_tiles[currentLayer][gridX][gridY].visualItem;
        m_tiles[currentLayer][gridX][gridY].visualItem = nullptr;
        m_tiles[currentLayer][gridX][gridY].srcX = -1;
        m_tiles[currentLayer][gridX][gridY].srcY = -1;
        m_tiles[currentLayer][gridX][gridY].spriteSheetName = "";
    }
}

void MapScene::paintTile(QPointF scenePos) {
    if (currentBrush.isNull())
        return;

    int gridX = static_cast<int>(scenePos.x()) / EditorConfig::TILE_SIZE;
    int gridY = static_cast<int>(scenePos.y()) / EditorConfig::TILE_SIZE;

    if (!checkGridBounds(gridX, gridY))
        return;

    // Replace existing tile if present
    replaceTileIfExists(gridX, gridY);

    // Create a new tile at the grid position
    QGraphicsPixmapItem* newTile = new QGraphicsPixmapItem(currentBrush);

    newTile->setPos(gridX * EditorConfig::TILE_SIZE, gridY * EditorConfig::TILE_SIZE);
    newTile->setZValue(currentLayer);

    addItem(newTile);

    m_tiles[currentLayer][gridX][gridY].visualItem = newTile;
    m_tiles[currentLayer][gridX][gridY].srcX = currentBrushSrcX;
    m_tiles[currentLayer][gridX][gridY].srcY = currentBrushSrcY;
    m_tiles[currentLayer][gridX][gridY].spriteSheetName = currentBrushSpriteSheetName;
}

void MapScene::eraseTile(QPointF scenePos) {
    int gridX = static_cast<int>(scenePos.x()) / EditorConfig::TILE_SIZE;
    int gridY = static_cast<int>(scenePos.y()) / EditorConfig::TILE_SIZE;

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

    int left = int(rect.left()) - (int(rect.left()) % EditorConfig::TILE_SIZE);
    int top = int(rect.top()) - (int(rect.top()) % EditorConfig::TILE_SIZE);

    // Vertical lines
    for (int x = left; x < rect.right(); x += EditorConfig::TILE_SIZE) {
        painter->drawLine(x, rect.top(), x, rect.bottom());
    }

    // Horizontal lines
    for (int y = top; y < rect.bottom(); y += EditorConfig::TILE_SIZE) {
        painter->drawLine(rect.left(), y, rect.right(), y);
    }
}

void MapScene::drawBackground(QPainter* painter, const QRectF& rect) {
    painter->fillRect(rect, Qt::gray);
}

QJsonDocument MapScene::generateMapJson() const {
    // Root object
    QJsonObject rootObj;
    rootObj["format_version"] = 1;
    rootObj["id"] = "granja";
    rootObj["type"] = "farm";
    rootObj["width"] = EditorConfig::MAP_WIDTH;
    rootObj["height"] = EditorConfig::MAP_HEIGHT;
    rootObj["tile_size"] = EditorConfig::TILE_SIZE;

    // Levels
    QJsonArray levelsArray;
    QJsonObject level0;
    level0["level"] = 0;

    // Layers
    QJsonArray layersArray;

    // Matrix
    for (int l = 0; l < EditorConfig::LAYER_COUNT; ++l) {
        QJsonObject layerObject;
        layerObject["id"] = EditorConfig::LAYER_NAMES[l];

        QJsonArray tiles2DArray;

        for (int y = 0; y < EditorConfig::MAP_HEIGHT; ++y) {
            QJsonArray rowArray;

            for (int x = 0; x < EditorConfig::MAP_WIDTH; ++x) {
                const TileData& tile = m_tiles[l][x][y];

                if (tile.srcX == -1) {
                    rowArray.append("EMPTY");
                } else {
                    QString logicalId = EditorConfig::getTileLogicalId(tile.spriteSheetName,
                                                                       tile.srcX, tile.srcY);
                    rowArray.append(logicalId);
                }
            }
            tiles2DArray.append(rowArray);
        }

        layerObject["tiles"] = tiles2DArray;
        layersArray.append(layerObject);
    }

    level0["layers"] = layersArray;

    level0["triggers"] = QJsonArray();

    levelsArray.append(level0);
    rootObj["levels"] = levelsArray;

    return QJsonDocument(rootObj);
}
