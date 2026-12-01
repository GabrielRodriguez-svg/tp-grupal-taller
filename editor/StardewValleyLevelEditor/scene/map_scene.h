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
#include "tools/paint_tool.h"
#include "tools/trigger_tool.h"

class AssetLibrary;
class BrushState;
class MapTool;
class QKeyEvent;
class SubZone;

// Drawing order of the map items, from bottom to top. Tile layers use their index (0 to
// LAYER_COUNT - 1)
namespace ZOrder {
constexpr qreal TRIGGER_MARKERS = 9000;  // Trigger sources and destinations
constexpr qreal BRUSH_PREVIEW = 10000;   // The tile or prefab about to be painted
constexpr qreal TOOL_OUTLINE = 10001;    // Brush preview outline / trigger hover outline
}  // namespace ZOrder

// Draws ONE subzone (The tile data and the editing rules live in SubZone) and sends the user's
// mouse and keyboard input to the tool of the current layer: PaintTool in the tile layers,
// TriggerTool in the trigger layer. This class only keeps the graphic items (SubZone, the assets
// and the brush outlive the scene) Every tile is drawn from the AssetLibrary
// What is shown through MapView (the camera), one scene per subzone
class MapScene: public QGraphicsScene {
    Q_OBJECT

public:
    MapScene(SubZone& subZone, const AssetLibrary& assets, const BrushState& brushState,
             QObject* parent = nullptr);

    const SubZone& subZone() const;
    int currentLayer() const;

    // Rebuilds every graphic item from the subzone data. Tiles without an image in the asset
    // library are not drawn. Returns how many tiles had no image
    int redrawFromSubZone();
    // Redraws the given cells of a layer from the subzone data (the tools call it after editing
    // the subzone). Returns how many tiles had no image
    int refreshCells(int layer, const QVector<QPoint>& cells);
    // The subzone was resized: redraws it and moves the scene bounds to the new size
    void applySubZoneSize();
    // Shows or hides a red tint over every cell that blocks movement
    void setCollisionsVisible(bool visible);

    // The mouse is over `scenePos` without going through the scene events
    void hoverAt(QPointF scenePos);
    // The mouse left the map view: the active tool hides its preview
    void hoverLeft();
    // Sends a key to the active tool, also when the map view doesn't have the focus (the window
    // forwards Escape). Returns true if the tool used it
    bool handleKey(int key);

public slots:
    void setCurrentLayer(int layer);

protected:
    void drawForeground(QPainter* painter, const QRectF& rect) override;
    void drawBackground(QPainter* painter, const QRectF& rect) override;

    void mousePressEvent(QGraphicsSceneMouseEvent* event) override;
    void mouseMoveEvent(QGraphicsSceneMouseEvent* event) override;
    void keyPressEvent(QKeyEvent* event) override;

signals:
    // Only in the trigger layer (emitted by TriggerTool): a tile of the subzone was clicked
    void tileClicked(const QPoint& tile, Qt::MouseButton button);
    void cancelRequested();      // Escape was pressed in the trigger layer
    void brushClearRequested();  // Escape was pressed in a tile layer (emitted by PaintTool)
    void currentLayerChanged(int layer);

private:
    int m_currentLayer;
    QRectF mapBounds() const;

    SubZone* m_subZone;
    const AssetLibrary* m_assets;

    PaintTool m_paintTool;
    TriggerTool m_triggerTool;

    // Last tile under the mouse, so the active tool can refresh its preview when the layer or the
    // brush change
    QPoint m_hoverTile;
    bool m_isHovering;
    bool m_collisionsVisible = false;

    // Graphic item drawn for each cell of each layer (nullptr where nothing is drawn)
    // Indexed: [layer][y][x] like the cells in subzone
    std::array<QVector<QVector<QGraphicsPixmapItem*>>, EditorConfig::LAYER_COUNT> m_tileItems;

    MapTool* activeTool();
    void refreshActiveTool();

    void updateSceneRect();
    void resetTileItems();
    QGraphicsPixmapItem*& tileItemAt(int layer, QPoint tile);
    void setTileItem(int layer, QPoint tile, const QPixmap& image);
    void clearTileItem(int layer, QPoint tile);
};

#endif  // MAP_SCENE_H
