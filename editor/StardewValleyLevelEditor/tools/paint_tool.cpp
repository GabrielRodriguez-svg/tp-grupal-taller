#include "tools/paint_tool.h"

#include <QColor>
#include <QGraphicsPixmapItem>
#include <QGraphicsRectItem>
#include <QImage>
#include <QPainter>
#include <QPen>
#include <QRect>
#include <QSize>
#include <QVector>

#include "catalog/asset_library.h"
#include "core/editor_config.h"
#include "core/grid.h"
#include "model/sub_zone.h"
#include "scene/map_scene.h"
#include "tools/brush_state.h"

namespace {
constexpr qreal PREVIEW_OPACITY = 0.45;
const QColor VALID_PLACEMENT_COLOR(80, 230, 100);
const QColor INVALID_PLACEMENT_COLOR(240, 70, 70);
const QColor BLOCKED_TILE_TINT(255, 40, 40, 110);  // Cells of a prefab that are already occupied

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

PaintTool::PaintTool(MapScene& scene, SubZone& subZone, const AssetLibrary& assets,
                     const BrushState& brushState):
        m_scene(scene),
        m_subZone(subZone),
        m_assets(assets),
        m_brushState(brushState),
        m_preview(new QGraphicsPixmapItem()),
        m_previewOutline(new QGraphicsRectItem()) {
    m_preview->setOpacity(PREVIEW_OPACITY);
    m_preview->setZValue(ZOrder::BRUSH_PREVIEW);
    m_preview->setAcceptedMouseButtons(Qt::NoButton);  // Ignore mouse events for the preview
    scene.addItem(m_preview);

    m_previewOutline->setZValue(ZOrder::TOOL_OUTLINE);
    m_previewOutline->setAcceptedMouseButtons(Qt::NoButton);
    m_previewOutline->setBrush(Qt::NoBrush);  // Transparent fill
    scene.addItem(m_previewOutline);

    m_preview->hide();
    m_previewOutline->hide();
}

void PaintTool::mousePress(QPoint tile, Qt::MouseButton button) {
    if (button == Qt::LeftButton) {
        if (m_brushState.brush().type == Brush::Type::Prefab) {
            placePrefab(tile);
        } else {
            paintTile(tile);
        }
    } else if (button == Qt::RightButton) {
        eraseTile(tile);
    }
    updatePreview(tile);
}

void PaintTool::mouseMove(QPoint tile, Qt::MouseButtons buttons) {
    // Dragging paints single tiles only: a prefab is placed with one click
    if (buttons & Qt::LeftButton) {
        if (m_brushState.brush().type == Brush::Type::Tile) {
            paintTile(tile);
        }
    } else if (buttons & Qt::RightButton) {
        eraseTile(tile);
    }
    updatePreview(tile);
}

bool PaintTool::keyPress(int key) {
    if (key != Qt::Key_Escape) {
        return false;
    }
    emit m_scene.brushClearRequested();
    return true;
}

void PaintTool::deactivate() {
    m_preview->hide();
    m_previewOutline->hide();
}

void PaintTool::paintTile(QPoint tile) {
    const int layer = m_scene.currentLayer();
    const Brush& brush = m_brushState.brush();
    if (layer >= EditorConfig::LAYER_COUNT || brush.type != Brush::Type::Tile) {
        return;
    }

    // The subzone decides if the tile can be painted there
    if (m_subZone.paintTile(layer, tile, brush.tile)) {
        m_scene.refreshCells(layer, {tile});
    }
}

void PaintTool::placePrefab(QPoint tile) {
    const int layer = m_scene.currentLayer();
    const Brush& brush = m_brushState.brush();
    if (layer >= EditorConfig::LAYER_COUNT || brush.type != Brush::Type::Prefab) {
        return;
    }

    const QPoint origin = brushOrigin(tile);
    if (!m_subZone.placePrefab(layer, origin, brush.tilesetId, brush.prefab)) {
        return;
    }

    // TODO: Consider whether we want to allow placing fully transparent tiles as part of a prefab
    // (see isFullyTransparent)

    QVector<QPoint> prefabCells;
    for (int x = 0; x < brush.prefab.widthTiles; ++x) {
        for (int y = 0; y < brush.prefab.heightTiles; ++y) {
            prefabCells.append(origin + QPoint(x, y));
        }
    }
    m_scene.refreshCells(layer, prefabCells);
}

void PaintTool::eraseTile(QPoint tile) {
    const int layer = m_scene.currentLayer();
    if (layer >= EditorConfig::LAYER_COUNT) {
        return;
    }

    // Erasing a cell of a prefab erases the whole prefab, so redraw every cell that changed
    m_scene.refreshCells(layer, m_subZone.erase(layer, tile));
}

QPoint PaintTool::brushOrigin(QPoint tile) const {
    // Prefabs are anchored at the middle of their bottom row or the leftmost tile of their bottom
    // row if they have an even width
    const Brush& brush = m_brushState.brush();
    if (brush.type != Brush::Type::Prefab) {
        return tile;
    }
    return QPoint(tile.x() - (brush.prefab.widthTiles - 1) / 2,
                  tile.y() - (brush.prefab.heightTiles - 1));
}

QPixmap PaintTool::brushImage() const {
    const Brush& brush = m_brushState.brush();
    switch (brush.type) {
        case Brush::Type::Tile:
            return m_assets.tileImage(brush.tile);
        case Brush::Type::Prefab: {
            const QPixmap spritesheet = m_assets.spritesheet(brush.tilesetId);
            if (spritesheet.isNull()) {
                return QPixmap();
            }
            return spritesheet.copy(
                    Grid::tileAreaToPixels(brush.prefab.sourceX, brush.prefab.sourceY,
                                           brush.prefab.widthTiles, brush.prefab.heightTiles));
        }
        case Brush::Type::None:
            break;
    }
    return QPixmap();
}

void PaintTool::updatePreview(QPoint tile) {
    const int layer = m_scene.currentLayer();
    const Brush& brush = m_brushState.brush();
    QPixmap previewImage = brushImage();
    if (layer >= EditorConfig::LAYER_COUNT || previewImage.isNull()) {
        deactivate();
        return;
    }

    const bool isPrefab = brush.type == Brush::Type::Prefab;
    const QPoint origin = brushOrigin(tile);
    const QSize size = brush.size();
    const bool valid = isPrefab ? m_subZone.canPlacePrefab(layer, QRect(origin, size)) :
                                  m_subZone.canPaintTile(layer, origin);

    // Tint in red the cells of the prefab that are already occupied
    if (isPrefab) {
        QPainter previewPainter(&previewImage);
        for (int x = 0; x < size.width(); ++x) {
            for (int y = 0; y < size.height(); ++y) {
                if (m_subZone.isOccupied(layer, origin + QPoint(x, y))) {
                    previewPainter.fillRect(Grid::tileAreaToPixels(x, y), BLOCKED_TILE_TINT);
                }
            }
        }
    }

    m_preview->setPixmap(previewImage);
    m_preview->setToolTip(isPrefab ? brush.prefab.name : QString());
    const QPointF originScenePos = Grid::tileToScene(origin);
    m_preview->setPos(originScenePos);
    m_previewOutline->setRect(Grid::tileAreaToScene(QRect(QPoint(0, 0), size)));
    m_previewOutline->setPos(originScenePos);
    m_previewOutline->setPen(QPen(valid ? VALID_PLACEMENT_COLOR : INVALID_PLACEMENT_COLOR, 1));
    m_preview->show();
    m_previewOutline->show();
}
