#include "scene/map_scene.h"

#include <QColor>
#include <QImage>
#include <QJsonArray>
#include <QKeyEvent>
#include <QPainter>
#include <QPen>
#include <optional>
#include <utility>

#include "core/grid.h"
#include "core/tile_ref.h"
#include "model/sub_zone.h"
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

MapScene::MapScene(int subZoneId, QObject* parent):
        QGraphicsScene(parent),
        m_currentLayer(0),
        m_brushMode(BrushMode::None),
        m_currentTileSource(-1, -1),
        m_placementPreview(nullptr),
        m_placementPreviewOutline(nullptr),
        m_hasMousePosition(false),
        m_areaSelectionTool(new AreaSelectionTool(this)),
        m_subZone(std::make_unique<SubZone>(subZoneId, EditorConfig::MAP_SIZE)) {
    resetTileItems();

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

const SubZone& MapScene::subZone() const { return *m_subZone; }

QRectF MapScene::mapBounds() const {
    return Grid::tileAreaToScene(QRect(QPoint(0, 0), m_subZone->size()));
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


QGraphicsPixmapItem*& MapScene::tileItemAt(int layer, QPoint tile) {
    return m_tileItems[layer][tile.y()][tile.x()];
}

void MapScene::resetTileItems() {
    const QSize size = m_subZone->size();
    for (int layer = 0; layer < EditorConfig::LAYER_COUNT; ++layer) {
        for (const QVector<QGraphicsPixmapItem*>& row: m_tileItems[layer]) {
            for (QGraphicsPixmapItem* item: row) {
                if (item) {
                    removeItem(item);
                    delete item;
                }
            }
        }
        m_tileItems[layer] = QVector<QVector<QGraphicsPixmapItem*>>(
                size.height(), QVector<QGraphicsPixmapItem*>(size.width(), nullptr));
    }
}

void MapScene::setTileItem(int layer, QPoint tile, const QPixmap& image) {
    clearTileItem(layer, tile);
    QGraphicsPixmapItem* item = addPixmap(image);
    item->setPos(Grid::tileToScene(tile));
    item->setZValue(layer);
    tileItemAt(layer, tile) = item;
}

void MapScene::clearTileItem(int layer, QPoint tile) {
    QGraphicsPixmapItem*& item = tileItemAt(layer, tile);
    if (item) {
        removeItem(item);
        delete item;
        item = nullptr;
    }
}

void MapScene::paintTile(QPointF scenePos) {
    if (m_currentLayer >= EditorConfig::LAYER_COUNT || m_brushMode != BrushMode::Tile ||
        m_currentBrushImage.isNull())
        return;

    // The subzone decides if the tile can be painted there (inside the map, not over a prefab)
    const QPoint tile = Grid::sceneToTile(scenePos);
    const TileRef brushTile{m_currentTilesetId, m_currentTileSource.x(), m_currentTileSource.y()};
    if (!m_subZone->paintTile(m_currentLayer, tile, brushTile)) {
        return;
    }

    setTileItem(m_currentLayer, tile, m_currentBrushImage);
    updatePlacementPreview(scenePos);
}

QPoint MapScene::prefabPlacementOrigin(QPointF scenePos) const {
    // Prefabs are anchored at the middle of their bottom row or the leftmost tile of their bottom
    // row if they have an even width
    const QPoint anchor = Grid::sceneToTile(scenePos);
    if (m_brushMode != BrushMode::Prefab) {
        return anchor;
    }
    return QPoint(anchor.x() - (m_currentPrefab.widthTiles - 1) / 2,
                  anchor.y() - (m_currentPrefab.heightTiles - 1));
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

    const QPoint origin = prefabPlacementOrigin(scenePos);
    const int widthTiles = m_brushMode == BrushMode::Prefab ? m_currentPrefab.widthTiles : 1;
    const int heightTiles = m_brushMode == BrushMode::Prefab ? m_currentPrefab.heightTiles : 1;
    const bool valid =
            m_brushMode == BrushMode::Prefab ?
                    m_subZone->canPlacePrefab(m_currentLayer,
                                              QRect(origin, QSize(widthTiles, heightTiles))) :
                    m_subZone->canPaintTile(m_currentLayer, origin);

    // Tint in red the cells of the prefab that are already occupied
    QPixmap previewImage = m_currentBrushImage;
    if (m_brushMode == BrushMode::Prefab) {
        QPainter previewPainter(&previewImage);
        const QColor blockedTileTint(255, 40, 40, 110);
        for (int x = 0; x < m_currentPrefab.widthTiles; ++x) {
            for (int y = 0; y < m_currentPrefab.heightTiles; ++y) {
                if (m_subZone->isOccupied(m_currentLayer, origin + QPoint(x, y))) {
                    previewPainter.fillRect(Grid::tileAreaToPixels(x, y), blockedTileTint);
                }
            }
        }
    }

    m_placementPreview->setPixmap(previewImage);
    m_placementPreview->setToolTip(m_brushMode == BrushMode::Prefab ? m_currentPrefab.name :
                                                                      QString());
    const QPointF originScenePos = Grid::tileToScene(origin);
    m_placementPreview->setPos(originScenePos);
    m_placementPreviewOutline->setRect(Grid::tileAreaToScene(QRect(0, 0, widthTiles, heightTiles)));
    m_placementPreviewOutline->setPos(originScenePos);
    m_placementPreviewOutline->setPen(QPen(valid ? QColor(80, 230, 100) : QColor(240, 70, 70), 1));
    m_placementPreview->show();
    m_placementPreviewOutline->show();
}

void MapScene::placePrefab(QPointF scenePos) {
    if (m_currentLayer >= EditorConfig::LAYER_COUNT || m_brushMode != BrushMode::Prefab ||
        m_currentBrushImage.isNull()) {
        return;
    }

    const QPoint origin = prefabPlacementOrigin(scenePos);
    if (!m_subZone->placePrefab(m_currentLayer, origin, m_currentTilesetId, m_currentPrefab)) {
        return;
    }

    // Draw each cell with its piece of the prefab image
    for (int x = 0; x < m_currentPrefab.widthTiles; ++x) {
        for (int y = 0; y < m_currentPrefab.heightTiles; ++y) {
            const QPixmap tileImage = m_currentBrushImage.copy(Grid::tileAreaToPixels(x, y));

            // bool isTransparent = isFullyTransparent(tileImage);
            // TODO: Consider whether we want to allow placing fully transparent tiles as part of a
            // prefab.
            //
            // if (isTransparent) {
            //     continue;
            // }

            setTileItem(m_currentLayer, origin + QPoint(x, y), tileImage);
        }
    }
    updatePlacementPreview(scenePos);
}

void MapScene::eraseTile(QPointF scenePos) {
    if (m_currentLayer >= EditorConfig::LAYER_COUNT) {
        return;
    }

    // Erasing a cell of a prefab erases the whole prefab, so redraw every cell that changed
    const QVector<QPoint> erasedCells =
            m_subZone->erase(m_currentLayer, Grid::sceneToTile(scenePos));
    for (const QPoint& cell: erasedCells) {
        clearTileItem(m_currentLayer, cell);
    }
    updatePlacementPreview(scenePos);
}

void MapScene::mousePressEvent(QGraphicsSceneMouseEvent* event) {
    if (m_areaSelectionTool->handleMousePress(event->scenePos(), event->button())) {
        event->accept();
        return;
    }

    if (m_currentLayer >= EditorConfig::LAYER_COUNT) {
        if (event->button() == Qt::RightButton) {
            const QPoint position = Grid::sceneToTile(event->scenePos());
            if (m_subZone->contains(position)) {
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

QJsonObject MapScene::generateSubZoneJson() const {
    QJsonObject subZoneObject;
    subZoneObject["subzone"] = m_subZone->id();

    const QSize size = m_subZone->size();
    QJsonArray layersArray;
    for (int layer = 0; layer < EditorConfig::LAYER_COUNT; ++layer) {
        QJsonArray tiles2DArray;
        for (int y = 0; y < size.height(); ++y) {
            QJsonArray rowArray;
            for (int x = 0; x < size.width(); ++x) {
                rowArray.append(m_subZone->tileAt(layer, QPoint(x, y)).toString());
            }
            tiles2DArray.append(rowArray);
        }

        QJsonObject layerObject;
        layerObject["type"] = layer;
        layerObject["tiles"] = tiles2DArray;
        layersArray.append(layerObject);
    }

    QJsonArray prefabPlacementsArray;
    for (const PrefabPlacement& placement: m_subZone->prefabPlacements()) {
        QJsonObject prefabPlacement;
        prefabPlacement["tilesetId"] = placement.tilesetId;
        prefabPlacement["prefabId"] = placement.prefabId;
        prefabPlacement["layer"] = placement.layer;
        prefabPlacement["x"] = placement.area.x();
        prefabPlacement["y"] = placement.area.y();
        prefabPlacementsArray.append(prefabPlacement);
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

    // Everything is read into a new subzone first, so this scene is only changed if the whole
    // subzone is valid
    auto loadedSubZone = std::make_unique<SubZone>(m_subZone->id(), EditorConfig::MAP_SIZE);
    QVector<bool> foundLayers(EditorConfig::LAYER_COUNT, false);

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

                // INVALID Tile format
                const QString tileString = tileValue.toString();
                const std::optional<TileRef> tileRef = TileRef::parse(tileString);
                if (!tileRef) {
                    errorMessage = "A tile reference must use the format tilesetId:x,y.";
                    return false;
                }
                if (tileRef->isEmpty()) {
                    continue;
                }

                loadedSubZone->paintTile(layerIndex, QPoint(x, y), *tileRef);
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
        const PrefabDefinition prefab = prefabs.value(prefabKey(tilesetId, prefabId));
        const QRect area(originX, originY, prefab.widthTiles, prefab.heightTiles);
        if (tilesetId.isEmpty() || prefabId.isEmpty() || prefab.id.isEmpty() || originX < 0 ||
            originY < 0 || originX + prefab.widthTiles > width ||
            originY + prefab.heightTiles > height ||
            !loadedSubZone->restorePrefabPlacement(layer, area, tilesetId, prefabId)) {
            errorMessage = "A prefab placement has an invalid ID, layer, or position.";
            return false;
        }
    }

    // The whole subzone is valid: replace the current one and draw it
    m_subZone = std::move(loadedSubZone);
    resetTileItems();

    const QSize size = m_subZone->size();
    for (int layer = 0; layer < EditorConfig::LAYER_COUNT; ++layer) {
        for (int y = 0; y < size.height(); ++y) {
            for (int x = 0; x < size.width(); ++x) {
                const TileRef& tile = m_subZone->tileAt(layer, QPoint(x, y));
                if (tile.isEmpty()) {
                    continue;
                }
                const QPixmap tileImage = tileImages.value(tile.toString());
                if (tileImage.isNull()) {
                    ++unresolvedTileCount;
                    continue;
                }
                setTileItem(layer, QPoint(x, y), tileImage);
            }
        }
    }
    return true;
}
