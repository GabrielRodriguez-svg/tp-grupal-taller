#ifndef MAP_SCENE_H
#define MAP_SCENE_H

#include <QColor>
#include <QGraphicsPixmapItem>
#include <QGraphicsRectItem>
#include <QGraphicsScene>
#include <QGraphicsSceneMouseEvent>
#include <QPainter>
#include <QPixmap>
#include <QPoint>
#include <QRect>
#include <QRectF>
#include <QSize>
#include <QVector>
#include <array>

#include "core/editor_config.h"

class AreaSelectionTool;
class AssetLibrary;
class BrushState;
class QKeyEvent;
class SubZone;

// Draws ONE subzone and manages the user's mouse input, transforming them to subzone edit (The tile
// data and the editing rules live in SubZone) This class only keeps the graphic items (SubZone, the
// assets and the brush outlive the scene) Every tile is drawn from the AssetLibrary
class MapScene: public QGraphicsScene {
    Q_OBJECT

public:
    MapScene(SubZone& subZone, const AssetLibrary& assets, const BrushState& brushState,
             QObject* parent = nullptr);

    const SubZone& subZone() const;

    // Rebuilds every graphic item from the subzone data. Tiles without an image in the asset
    // library are not drawn and are counted in `unresolvedTileCount`
    void redrawFromSubZone(int& unresolvedTileCount);
    void updatePlacementPreview(const QPointF scenePos);
    int currentLayer() const;

    void beginAreaSelection(const QString& label, const QColor& color,
                            const QSize& requiredSize = QSize());
    void cancelAreaSelection();

public slots:
    void setCurrentLayer(int layer);
    void clearPlacementPreview();

protected:
    void drawForeground(QPainter* painter, const QRectF& rect) override;
    void drawBackground(QPainter* painter, const QRectF& rect) override;

    void mousePressEvent(QGraphicsSceneMouseEvent* event) override;
    void mouseMoveEvent(QGraphicsSceneMouseEvent* event) override;
    void mouseReleaseEvent(QGraphicsSceneMouseEvent* event) override;
    void keyPressEvent(QKeyEvent* event) override;

signals:
    void tileRightClicked(const QPoint& tilePosition);
    void currentLayerChanged(int layer);

    void areaSelected(const QRect& area);
    void areaSelectionCancelled();

private:
    int m_currentLayer;
    QRectF mapBounds() const;

    QGraphicsPixmapItem* m_placementPreview;
    QGraphicsRectItem* m_placementPreviewOutline;

    QPointF m_lastMousePosition;
    bool m_hasMousePosition;
    AreaSelectionTool* m_areaSelectionTool;

    SubZone* m_subZone;
    const AssetLibrary* m_assets;
    const BrushState* m_brushState;

    // Graphic item drawn for each cell of each layer (nullptr where nothing is drawn)
    // Indexed: [layer][y][x] like the cells in subzone
    std::array<QVector<QVector<QGraphicsPixmapItem*>>, EditorConfig::LAYER_COUNT> m_tileItems;

    void paintTile(QPointF scenePos);
    void placePrefab(QPointF scenePos);
    void eraseTile(QPointF scenePos);
    QPoint prefabPlacementOrigin(QPointF scenePos) const;
    QPixmap brushPreviewImage() const;  // Image of the current brush (null if there is none)
    void handleBrushChanged();

    void resetTileItems();
    QGraphicsPixmapItem*& tileItemAt(int layer, QPoint tile);
    void setTileItem(int layer, QPoint tile, const QPixmap& image);
    void clearTileItem(int layer, QPoint tile);
    // Redraws the given cells from the subzone data. Returns how many tiles had no image
    int refreshCells(int layer, const QVector<QPoint>& cells);
};

#endif  // MAP_SCENE_H
