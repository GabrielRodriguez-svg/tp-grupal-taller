#include "mapscene.h"


MapScene::MapScene(QObject* parent):
        QGraphicsScene{parent},
        tileSize{16},
        currentLayer{0},
        currentBrushSrcX{-1},
        currentBrushSrcY{-1} {
    setSceneRect(0, 0, 50 * tileSize, 50 * tileSize);
}

void MapScene::setCurrentBrush(const QPixmap& brush, const int srcX, const int srcY,
                               const QString& spriteSheetName) {
    currentBrush = brush;
    currentBrushSrcX = srcX;
    currentBrushSrcY = srcY;
    currentBrushSpriteSheetName = spriteSheetName;
}

void MapScene::setCurrentLayer(int layer) {
    if (layer >= 0 && layer < 3) {
        currentLayer = layer;
    }
}

bool MapScene::checkGridBounds(const int& gridX, const int& gridY) {
    if (gridX < 0 || gridX >= 50 || gridY < 0 || gridY >= 50)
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

    m_tiles[currentLayer][gridX][gridY].visualItem = newTile;
    m_tiles[currentLayer][gridX][gridY].srcX = currentBrushSrcX;
    m_tiles[currentLayer][gridX][gridY].srcY = currentBrushSrcY;
    m_tiles[currentLayer][gridX][gridY].spriteSheetName = currentBrushSpriteSheetName;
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

const QString LAYER_NAMES[3] = {"ground", "structures", "objects"};

QString getTileLogicalId(const QString& sheetName, int srcX, int srcY) {
    if (sheetName == "ground_01_16x16.png") {
        if (srcX == 0 && srcY == 0)
            return "GRASS";
        if (srcX == 1 && srcY == 0)
            return "WATER";
        if (srcX == 2 && srcY == 0)
            return "SOIL";
        if (srcX == 0 && srcY == 1)
            return "VPATH";
    }

    return "UNKNOWN";
}

QJsonDocument MapScene::generateMapJson() const {
    // Root object
    QJsonObject rootObj;
    rootObj["format_version"] = 1;
    rootObj["id"] = "granja";
    rootObj["type"] = "farm";
    rootObj["width"] = 50;
    rootObj["height"] = 50;
    rootObj["tile_size"] = 16;

    // Levels
    QJsonArray levelsArray;
    QJsonObject level0;
    level0["level"] = 0;

    // Layers
    QJsonArray layersArray;

    // Matrix
    for (int l = 0; l < 3; ++l) {
        QJsonObject layerObject;
        layerObject["id"] = LAYER_NAMES[l];

        QJsonArray tiles2DArray;

        for (int y = 0; y < 50; ++y) {
            QJsonArray rowArray;

            for (int x = 0; x < 50; ++x) {
                const TileData& tile = m_tiles[l][x][y];

                if (tile.srcX == -1) {
                    rowArray.append("EMPTY");
                } else {
                    QString logicalId =
                            getTileLogicalId(tile.spriteSheetName, tile.srcX, tile.srcY);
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
