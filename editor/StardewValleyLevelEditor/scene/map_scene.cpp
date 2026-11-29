#include "scene/map_scene.h"

#include <QColor>
#include <QImage>
#include <QJsonArray>
#include <QKeyEvent>
#include <QPainter>
#include <QPen>
#include <QSet>
#include <cmath>

#include "tools/area_selection_tool.h"

namespace {
bool isFullyTransparent(const QPixmap& pixmap) {
    const QImage image = pixmap.toImage();
    if (!image.hasAlphaChannel()) {
        return false;
    }

    for (int y = 0; y < image.height(); ++y) {
        for (int x = 0; x < image.width(); ++x) {
            if (image.pixelColor(x, y).alpha() != 0) {
                return false;
            }
        }
    }
    return true;
}
}  // namespace

MapScene::MapScene(QObject* parent):
        QGraphicsScene(parent),
        m_currentLayer(0),
        m_brushMode(BrushMode::None),
        m_currentTileSource(-1, -1),
        m_nextPrefabPlacementId(1),
        m_placementPreview(nullptr),
        m_placementPreviewOutline(nullptr),
        m_hasMousePosition(false),
        m_areaSelectionTool(new AreaSelectionTool(this)) {

    connect(m_areaSelectionTool, &AreaSelectionTool::areaSelected, this, &MapScene::areaSelected);
    connect(m_areaSelectionTool, &AreaSelectionTool::selectionCancelled, this,
            &MapScene::areaSelectionCancelled);

    int margin = EditorConfig::MARGIN_SIZE * EditorConfig::TILE_SIZE;
    QRectF bounds = mapBounds();

    // Set the scene rectangle to have a margin around the map so we can zoom and pan still seeing
    // out of bound Right now it's: 10 x 16 = 160 pixels margin on each side of the map
    setSceneRect(bounds.adjusted(-margin, -margin, margin, margin));

    m_placementPreview = addPixmap(QPixmap());
    m_placementPreview->setOpacity(0.45);
    m_placementPreview->setZValue(10000);
    m_placementPreview->setAcceptedMouseButtons(
            Qt::NoButton);  // Ignore mouse events for the preview

    m_placementPreviewOutline = new QGraphicsRectItem();
    m_placementPreviewOutline->setZValue(10001);
    m_placementPreviewOutline->setAcceptedMouseButtons(Qt::NoButton);
    m_placementPreviewOutline->setBrush(Qt::NoBrush);  // Transparent fill
    addItem(m_placementPreviewOutline);

    m_placementPreview->hide();
    m_placementPreviewOutline->hide();
}

QRectF MapScene::mapBounds() const {
    return QRectF(0, 0, EditorConfig::MAP_WIDTH * EditorConfig::TILE_SIZE,
                  EditorConfig::MAP_HEIGHT * EditorConfig::TILE_SIZE);
}

void MapScene::setCurrentBrush(const QPixmap& brush, const int srcX, const int srcY,
                               const QString& tilesetId) {
    m_brushMode = brush.isNull() ? BrushMode::None : BrushMode::Tile;

    m_currentBrushImage = brush;
    m_currentTileSource = QPoint(srcX, srcY);
    m_currentTilesetId = tilesetId;

    // Reset prefab brush variables since we're switching to a tile brush
    m_currentPrefab = PrefabDefinition{};

    if (m_hasMousePosition) {
        updatePlacementPreview(m_lastMousePosition);
    }
}

void MapScene::setCurrentPrefabBrush(const QPixmap& image, int sourceX, int sourceY, int widthTiles,
                                     int heightTiles, const QString& tilesetId,
                                     const QString& prefabId, const QString& prefabName) {
    m_brushMode = image.isNull() ? BrushMode::None : BrushMode::Prefab;

    // Reset tile brush variables since we're switching to a prefab brush
    m_currentTileSource = QPoint(-1, -1);

    m_currentBrushImage = image;
    m_currentTilesetId = tilesetId;
    m_currentPrefab = {prefabId, prefabName, sourceX, sourceY, widthTiles, heightTiles};

    if (m_hasMousePosition) {
        updatePlacementPreview(m_lastMousePosition);
    }
}

void MapScene::setCurrentLayer(int layer) {
    if (layer >= 0 && layer <= EditorConfig::TRIGGER_LAYER) {
        m_currentLayer = layer;
        emit currentLayerChanged(layer);
        if (m_hasMousePosition) {
            updatePlacementPreview(m_lastMousePosition);
        }
    }
}

int MapScene::currentLayer() const { return m_currentLayer; }

void MapScene::clearPlacementPreview() {
    m_hasMousePosition = false;
    m_placementPreview->hide();
    m_placementPreviewOutline->hide();
    m_areaSelectionTool->hidePreview();
}

void MapScene::beginAreaSelection(const QString& label, const QColor& color,
                                  const QSize& requiredSize) {
    m_areaSelectionTool->beginSelection(label, color, requiredSize);
}

void MapScene::cancelAreaSelection() { m_areaSelectionTool->cancelSelection(); }


bool MapScene::checkGridBounds(const int& gridX, const int& gridY) {
    if (gridX < 0 || gridX >= EditorConfig::MAP_WIDTH || gridY < 0 ||
        gridY >= EditorConfig::MAP_HEIGHT)
        return false;
    return true;
}

void MapScene::replaceTileIfExists(int gridX, int gridY) {

    // Prefab replacement takes precedence over tile replacement!
    int placementId = m_tiles[m_currentLayer][gridX][gridY].prefabPlacementId;
    if (placementId != 0) {
        removePrefabPlacement(placementId);
        return;
    }

    // Tile replacement
    if (m_tiles[m_currentLayer][gridX][gridY].visualItem != nullptr) {
        removeItem(m_tiles[m_currentLayer][gridX][gridY].visualItem);
        delete m_tiles[m_currentLayer][gridX][gridY].visualItem;
        m_tiles[m_currentLayer][gridX][gridY] = TileData{};
    }
}

void MapScene::removePrefabPlacement(int placementId) {
    for (int x = 0; x < EditorConfig::MAP_WIDTH; ++x) {
        for (int y = 0; y < EditorConfig::MAP_HEIGHT; ++y) {
            TileData& tile = m_tiles[m_currentLayer][x][y];
            if (tile.prefabPlacementId != placementId) {
                continue;
            }
            if (tile.visualItem) {
                removeItem(tile.visualItem);
                delete tile.visualItem;
            }
            tile = TileData{};
        }
    }
}

void MapScene::paintTile(QPointF scenePos) {
    if (m_currentLayer >= EditorConfig::LAYER_COUNT || m_brushMode != BrushMode::Tile ||
        m_currentBrushImage.isNull())
        return;

    int gridX = static_cast<int>(std::floor(scenePos.x() / EditorConfig::TILE_SIZE));
    int gridY = static_cast<int>(std::floor(scenePos.y() / EditorConfig::TILE_SIZE));

    if (!checkGridBounds(gridX, gridY))
        return;

    if (m_tiles[m_currentLayer][gridX][gridY].prefabPlacementId != 0) {
        return;
    }

    // Replace existing tile if present
    replaceTileIfExists(gridX, gridY);

    // Create a new tile at the grid position
    QGraphicsPixmapItem* newTile = new QGraphicsPixmapItem(m_currentBrushImage);

    newTile->setPos(gridX * EditorConfig::TILE_SIZE, gridY * EditorConfig::TILE_SIZE);
    newTile->setZValue(m_currentLayer);

    addItem(newTile);

    TileData& tile = m_tiles[m_currentLayer][gridX][gridY];
    tile.visualItem = newTile;
    tile.srcX = m_currentTileSource.x();
    tile.srcY = m_currentTileSource.y();
    tile.tilesetId = m_currentTilesetId;

    updatePlacementPreview(scenePos);
}

void MapScene::prefabPlacementOrigin(QPointF scenePos, int& originX, int& originY) const {
    int anchorX = static_cast<int>(std::floor(scenePos.x() / EditorConfig::TILE_SIZE));
    int anchorY = static_cast<int>(std::floor(scenePos.y() / EditorConfig::TILE_SIZE));
    if (m_brushMode == BrushMode::Prefab) {
        originX = anchorX - (m_currentPrefab.widthTiles - 1) / 2;
        originY = anchorY - (m_currentPrefab.heightTiles - 1);
    } else {
        originX = anchorX;
        originY = anchorY;
    }
}

bool MapScene::canPlacePrefab(int originX, int originY) const {

    // Check if the prefab placement is within the map bounds
    if (originX < 0 || originY < 0 ||
        originX + m_currentPrefab.widthTiles > EditorConfig::MAP_WIDTH ||
        originY + m_currentPrefab.heightTiles > EditorConfig::MAP_HEIGHT) {
        return false;
    }

    // Check if any of the tiles in the prefab placement area are already occupied by a tile or
    // another prefab
    for (int x = originX; x < originX + m_currentPrefab.widthTiles; ++x) {
        for (int y = originY; y < originY + m_currentPrefab.heightTiles; ++y) {
            if (isTileOccupied(x, y)) {
                return false;
            }
        }
    }
    return true;
}

void MapScene::updatePlacementPreview(const QPointF scenePos) {
    m_lastMousePosition = scenePos;
    m_hasMousePosition = true;

    if (m_currentLayer >= EditorConfig::LAYER_COUNT || m_brushMode == BrushMode::None ||
        m_currentBrushImage.isNull()) {
        m_placementPreview->hide();
        m_placementPreviewOutline->hide();
        return;
    }

    int originX;
    int originY;
    prefabPlacementOrigin(scenePos, originX, originY);

    const int widthTiles = m_brushMode == BrushMode::Prefab ? m_currentPrefab.widthTiles : 1;
    const int heightTiles = m_brushMode == BrushMode::Prefab ? m_currentPrefab.heightTiles : 1;
    const bool valid =
            m_brushMode == BrushMode::Prefab ?
                    canPlacePrefab(originX, originY) :
                    checkGridBounds(originX, originY) &&
                            m_tiles[m_currentLayer][originX][originY].prefabPlacementId == 0;
    QPixmap previewImage = m_currentBrushImage;
    if (m_brushMode == BrushMode::Prefab) {
        QPainter previewPainter(&previewImage);
        const QColor blockedTileTint(255, 40, 40, 110);
        for (int x = 0; x < m_currentPrefab.widthTiles; ++x) {
            for (int y = 0; y < m_currentPrefab.heightTiles; ++y) {
                const int gridX = originX + x;
                const int gridY = originY + y;
                if (!checkGridBounds(gridX, gridY) || !isTileOccupied(gridX, gridY)) {
                    continue;
                }

                previewPainter.fillRect(
                        QRect(x * EditorConfig::TILE_SIZE, y * EditorConfig::TILE_SIZE,
                              EditorConfig::TILE_SIZE, EditorConfig::TILE_SIZE),
                        blockedTileTint);
            }
        }
    }

    m_placementPreview->setPixmap(previewImage);
    m_placementPreview->setToolTip(m_brushMode == BrushMode::Prefab ? m_currentPrefab.name :
                                                                      QString());
    m_placementPreview->setPos(originX * EditorConfig::TILE_SIZE,
                               originY * EditorConfig::TILE_SIZE);
    m_placementPreviewOutline->setRect(0, 0, widthTiles * EditorConfig::TILE_SIZE,
                                       heightTiles * EditorConfig::TILE_SIZE);
    m_placementPreviewOutline->setPos(originX * EditorConfig::TILE_SIZE,
                                      originY * EditorConfig::TILE_SIZE);
    m_placementPreviewOutline->setPen(QPen(valid ? QColor(80, 230, 100) : QColor(240, 70, 70), 1));
    m_placementPreview->show();
    m_placementPreviewOutline->show();
}

bool MapScene::isTileOccupied(int gridX, int gridY) const {
    const TileData& tile = m_tiles[m_currentLayer][gridX][gridY];
    return tile.visualItem || tile.prefabPlacementId != 0;
}

void MapScene::placePrefab(QPointF scenePos) {
    if (m_currentLayer >= EditorConfig::LAYER_COUNT || m_brushMode != BrushMode::Prefab ||
        m_currentBrushImage.isNull()) {
        return;
    }

    int originX;
    int originY;
    prefabPlacementOrigin(scenePos, originX, originY);
    if (!canPlacePrefab(originX, originY)) {
        return;
    }

    int placementId = m_nextPrefabPlacementId++;
    for (int x = 0; x < m_currentPrefab.widthTiles; ++x) {
        for (int y = 0; y < m_currentPrefab.heightTiles; ++y) {
            int sourceX = m_currentPrefab.sourceX + x;
            int sourceY = m_currentPrefab.sourceY + y;
            QPixmap tileImage = m_currentBrushImage.copy(
                    x * EditorConfig::TILE_SIZE, y * EditorConfig::TILE_SIZE,
                    EditorConfig::TILE_SIZE, EditorConfig::TILE_SIZE);
            TileData& tile = m_tiles[m_currentLayer][originX + x][originY + y];
            tile.prefabPlacementId = placementId;
            tile.prefabId = m_currentPrefab.id;
            tile.prefabOriginX = originX;
            tile.prefabOriginY = originY;

            // bool isTransparent = isFullyTransparent(tileImage);
            // TODO: Consider whether we want to allow placing fully transparent tiles as part of a
            // prefab.
            //
            // if (isTransparent) {
            //     continue;
            // }

            QGraphicsPixmapItem* visualItem = new QGraphicsPixmapItem(tileImage);
            visualItem->setPos((originX + x) * EditorConfig::TILE_SIZE,
                               (originY + y) * EditorConfig::TILE_SIZE);
            visualItem->setZValue(m_currentLayer);
            addItem(visualItem);

            tile.visualItem = visualItem;
            tile.srcX = sourceX;
            tile.srcY = sourceY;
            tile.tilesetId = m_currentTilesetId;
        }
    }
    updatePlacementPreview(scenePos);
}

void MapScene::eraseTile(QPointF scenePos) {
    if (m_currentLayer >= EditorConfig::LAYER_COUNT) {
        return;
    }

    int gridX = static_cast<int>(std::floor(scenePos.x() / EditorConfig::TILE_SIZE));
    int gridY = static_cast<int>(std::floor(scenePos.y() / EditorConfig::TILE_SIZE));

    if (!checkGridBounds(gridX, gridY))
        return;

    replaceTileIfExists(gridX, gridY);
    updatePlacementPreview(scenePos);
}

QPoint MapScene::gridPosition(const QPointF& scenePos, bool clampToMap) const {
    int gridX = static_cast<int>(std::floor(scenePos.x() / EditorConfig::TILE_SIZE));
    int gridY = static_cast<int>(std::floor(scenePos.y() / EditorConfig::TILE_SIZE));
    if (clampToMap) {
        gridX = qBound(0, gridX, EditorConfig::MAP_WIDTH - 1);
        gridY = qBound(0, gridY, EditorConfig::MAP_HEIGHT - 1);
    }
    return QPoint(gridX, gridY);
}

void MapScene::mousePressEvent(QGraphicsSceneMouseEvent* event) {
    if (m_areaSelectionTool->handleMousePress(event->scenePos(), event->button())) {
        event->accept();
        return;
    }

    if (m_currentLayer >= EditorConfig::LAYER_COUNT) {
        if (event->button() == Qt::RightButton) {
            QPoint position = gridPosition(event->scenePos(), false);
            if (checkGridBounds(position.x(), position.y())) {
                emit tileRightClicked(position);
            }
        }
        event->accept();
        return;
    }

    if (event->button() == Qt::LeftButton) {
        updatePlacementPreview(event->scenePos());
        if (m_brushMode == BrushMode::Prefab) {
            placePrefab(event->scenePos());
        } else {
            paintTile(event->scenePos());
        }
    } else if (event->button() == Qt::RightButton) {
        eraseTile(event->scenePos());
    }
    QGraphicsScene::mousePressEvent(event);
}

void MapScene::mouseMoveEvent(QGraphicsSceneMouseEvent* event) {
    if (m_areaSelectionTool->handleMouseMove(event->scenePos(), event->buttons())) {
        event->accept();
        return;
    }

    updatePlacementPreview(event->scenePos());
    if (event->buttons() & Qt::LeftButton) {
        if (m_brushMode == BrushMode::Tile) {
            paintTile(event->scenePos());
        }
    } else if (event->buttons() & Qt::RightButton) {
        eraseTile(event->scenePos());
    }
    QGraphicsScene::mouseMoveEvent(event);
}

void MapScene::mouseReleaseEvent(QGraphicsSceneMouseEvent* event) {
    if (m_areaSelectionTool->handleMouseRelease(event->scenePos(), event->button())) {
        event->accept();
        return;
    }
    QGraphicsScene::mouseReleaseEvent(event);
}

void MapScene::keyPressEvent(QKeyEvent* event) {
    if (m_areaSelectionTool->handleKeyPress(event->key())) {
        event->accept();
        return;
    }
    QGraphicsScene::keyPressEvent(event);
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

    // Pencil for grid lines
    QPen pen(QColor(255, 255, 255, 60));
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
    QRectF mapRect = mapBounds();
    painter->fillRect(rect,
                      QColor(70, 70, 70));  // Fill the entire background with a dark gray color
    painter->fillRect(rect.intersected(mapRect),
                      Qt::gray);  // Fill the map area with a lighter gray color
}

QJsonObject MapScene::generateSubZoneJson(int subZoneId) const {
    QJsonObject subZoneObject;
    subZoneObject["subzone"] = subZoneId;

    QJsonArray layersArray;
    QJsonArray prefabPlacementsArray;
    QSet<int> savedPrefabPlacementIds;

    for (int l = 0; l < EditorConfig::LAYER_COUNT; ++l) {
        QJsonObject layerObject;
        layerObject["type"] = l;

        QJsonArray tiles2DArray;

        for (int y = 0; y < EditorConfig::MAP_HEIGHT; ++y) {
            QJsonArray rowArray;

            for (int x = 0; x < EditorConfig::MAP_WIDTH; ++x) {
                const TileData& tile = m_tiles[l][x][y];

                if (tile.srcX < 0 || tile.srcY < 0 || tile.tilesetId.isEmpty()) {
                    rowArray.append("EMPTY");
                } else {
                    // Append the tile data in the format "tilesetId:srcX,srcY"
                    rowArray.append(
                            QString("%1:%2,%3").arg(tile.tilesetId).arg(tile.srcX).arg(tile.srcY));

                    // Append prefab placement data if applicable
                    if (tile.prefabPlacementId != 0 &&
                        !savedPrefabPlacementIds.contains(tile.prefabPlacementId)) {
                        QJsonObject prefabPlacement;
                        prefabPlacement["tilesetId"] = tile.tilesetId;
                        prefabPlacement["prefabId"] = tile.prefabId;
                        prefabPlacement["layer"] = l;
                        prefabPlacement["x"] = tile.prefabOriginX;
                        prefabPlacement["y"] = tile.prefabOriginY;
                        prefabPlacementsArray.append(prefabPlacement);
                        savedPrefabPlacementIds.insert(tile.prefabPlacementId);
                    }
                }
            }
            tiles2DArray.append(rowArray);
        }

        layerObject["tiles"] = tiles2DArray;
        layersArray.append(layerObject);
    }

    subZoneObject["layers"] = layersArray;
    subZoneObject["prefabPlacements"] = prefabPlacementsArray;
    return subZoneObject;
}

bool MapScene::loadSubZoneJson(const QJsonObject& subZoneObject, int width, int height,
                               const QHash<QString, QPixmap>& tileImages,
                               const QHash<QString, PrefabDefinition>& prefabs,
                               int& unresolvedTileCount, QString& errorMessage) {
    if (width < 1 || width > EditorConfig::MAP_WIDTH || height < 1 ||
        height > EditorConfig::MAP_HEIGHT) {
        errorMessage = "Las dimensiones de la subzona no son validas.";
        return false;
    }

    const QJsonArray layersArray = subZoneObject.value("layers").toArray();
    if (layersArray.size() != EditorConfig::LAYER_COUNT) {
        errorMessage = "La subzona no contiene todas las capas esperadas.";
        return false;
    }

    QVector<bool> foundLayers(EditorConfig::LAYER_COUNT, false);
    int unresolvedCount = 0;

    for (const QJsonValue& layerValue: layersArray) {

        // INVALID Layer format
        if (!layerValue.isObject()) {
            errorMessage = "Una capa de la subzona tiene un formato invalido.";
            return false;
        }

        // INVALID or DUPLICATED Layer
        const QJsonObject layerObject = layerValue.toObject();
        const int layerIndex = layerObject.value("type").toInt(-1);
        if (layerIndex < 0 || layerIndex >= EditorConfig::LAYER_COUNT ||
            foundLayers.at(layerIndex)) {
            errorMessage = "La subzona contiene un indice de capa invalido o duplicado.";
            return false;
        }

        // INVALID Amount of rows (Height)
        const QJsonArray rows = layerObject.value("tiles").toArray();
        if (rows.size() != height) {
            errorMessage = "Una capa no coincide con la altura indicada.";
            return false;
        }

        for (int y = 0; y < height; ++y) {

            // INVALID Row format
            const QJsonValue rowValue = rows.at(y);
            if (!rowValue.isArray()) {
                errorMessage = "Una fila de tiles tiene un formato invalido.";
                return false;
            }

            // INVALID Amount of columns (Widht)
            const QJsonArray row = rowValue.toArray();
            if (row.size() != width) {
                errorMessage = "Una capa no coincide con el ancho indicado.";
                return false;
            }

            for (int x = 0; x < width; ++x) {

                // INVALID Tile ID
                const QJsonValue tileValue = row.at(x);
                if (!tileValue.isString()) {
                    errorMessage = "La capa contiene un identificador de tile invalido.";
                    return false;
                }

                const QString tileString = tileValue.toString();
                if (tileString == "EMPTY") {
                    continue;
                }

                // INVALID Tile format
                const int separatorIndex = tileString.indexOf(':');
                const int coordinateSeparatorIndex =
                        separatorIndex >= 0 ? tileString.indexOf(',', separatorIndex + 1) : -1;
                if (separatorIndex <= 0 || coordinateSeparatorIndex <= separatorIndex + 1 ||
                    coordinateSeparatorIndex >= tileString.size() - 1 ||
                    tileString.indexOf(':', separatorIndex + 1) >= 0) {
                    errorMessage = "A tile reference must use the format tilesetId:x,y.";
                    return false;
                }
                bool sourceXIsNumber = false;
                bool sourceYIsNumber = false;
                const QStringView tileView{
                        tileString};  // QT warned about not using mid and using midRef instead but
                                      // that was deprecated in QT6
                const int sourceX = tileView.sliced(separatorIndex + 1,
                                                    coordinateSeparatorIndex - separatorIndex - 1)
                                            .toInt(&sourceXIsNumber);
                const int sourceY =
                        tileView.sliced(coordinateSeparatorIndex + 1).toInt(&sourceYIsNumber);
                if (!sourceXIsNumber || !sourceYIsNumber || sourceX < 0 || sourceY < 0) {
                    errorMessage = "A tile reference must use the format tilesetId:x,y.";
                    return false;
                }

                const QString tilesetId = tileString.left(separatorIndex);
                TileData& tile = m_tiles[layerIndex][x][y];
                tile.tilesetId = tilesetId;
                tile.srcX = sourceX;
                tile.srcY = sourceY;

                const QPixmap tileImage = tileImages.value(tileString);
                if (tileImage.isNull()) {
                    ++unresolvedCount;
                    continue;
                }

                QGraphicsPixmapItem* visualItem = addPixmap(tileImage);
                visualItem->setPos(x * EditorConfig::TILE_SIZE, y * EditorConfig::TILE_SIZE);
                visualItem->setZValue(layerIndex);

                tile.visualItem = visualItem;
            }
        }
        foundLayers[layerIndex] = true;
    }

    if (foundLayers.contains(false)) {
        errorMessage = "La subzona no contiene todas las capas esperadas.";
        return false;
    }

    // INVALID PrefabPlacements json
    const QJsonValue placementsValue = subZoneObject.value("prefabPlacements");
    if (!placementsValue.isUndefined() && !placementsValue.isArray()) {
        errorMessage = "The prefabPlacements field must be an array.";
        return false;
    }

    const QJsonArray placements = placementsValue.toArray();
    for (const QJsonValue& placementValue: placements) {

        // INVALID PrefabPlacement format
        if (!placementValue.isObject()) {
            errorMessage = "A prefab placement entry is not an object.";
            return false;
        }

        const QJsonObject placement = placementValue.toObject();
        const QString tilesetId = placement.value("tilesetId").toString();
        const QString prefabId = placement.value("prefabId").toString();
        const int layer = placement.value("layer").toInt(-1);
        const int originX = placement.value("x").toInt(-1);
        const int originY = placement.value("y").toInt(-1);
        const PrefabDefinition prefab = prefabs.value(QString("%1/%2").arg(tilesetId, prefabId));
        if (tilesetId.isEmpty() || prefabId.isEmpty() || prefab.id.isEmpty() || layer < 0 ||
            layer >= EditorConfig::LAYER_COUNT || originX < 0 || originY < 0 ||
            originX + prefab.widthTiles > width || originY + prefab.heightTiles > height) {
            errorMessage = "A prefab placement has an invalid ID, layer, or position.";
            return false;
        }

        const int placementId = m_nextPrefabPlacementId++;
        for (int x = 0; x < prefab.widthTiles; ++x) {
            for (int y = 0; y < prefab.heightTiles; ++y) {
                TileData& tile = m_tiles[layer][originX + x][originY + y];
                tile.prefabPlacementId = placementId;
                tile.prefabId = prefabId;
                tile.prefabOriginX = originX;
                tile.prefabOriginY = originY;
            }
        }
    }

    unresolvedTileCount += unresolvedCount;
    return true;
}
