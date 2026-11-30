#ifndef PAINT_TOOL_H
#define PAINT_TOOL_H

#include <QPixmap>
#include <QPoint>

#include "tools/map_tool.h"

class AssetLibrary;
class BrushState;
class MapScene;
class QGraphicsPixmapItem;
class QGraphicsRectItem;
class SubZone;

// Edits the tile layers with the shared brush: left click paints a tile (also dragging) or places
// a prefab (no dragging), right click erases (a whole prefab if the cell belongs to one)
// It shows the brush under the mouse (preview): green outline if it can go there, red if not
class PaintTool: public MapTool {
public:
    PaintTool(MapScene& scene, SubZone& subZone, const AssetLibrary& assets,
              const BrushState& brushState);

    void mousePress(QPoint tile, Qt::MouseButton button) override;
    void mouseMove(QPoint tile, Qt::MouseButtons buttons) override;
    // Escape asks to drop the brush (using the scene signal)
    bool keyPress(int key) override;
    void deactivate() override;

private:
    MapScene& m_scene;
    SubZone& m_subZone;
    const AssetLibrary& m_assets;
    const BrushState& m_brushState;

    // Owned by the scene (MapScene, added with addItem(item))
    QGraphicsPixmapItem* m_preview;
    QGraphicsRectItem* m_previewOutline;

    void paintTile(QPoint tile);
    void placePrefab(QPoint tile);
    void eraseTile(QPoint tile);
    void updatePreview(QPoint tile);
    // Top left corner of the brush when the mouse is over `tile`
    QPoint brushOrigin(QPoint tile) const;
    QPixmap brushImage() const;  // Null if there is no brush
};

#endif  // PAINT_TOOL_H
