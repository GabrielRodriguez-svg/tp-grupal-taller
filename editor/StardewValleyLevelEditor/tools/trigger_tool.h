#ifndef TRIGGER_TOOL_H
#define TRIGGER_TOOL_H

#include <QPoint>

#include "tools/map_tool.h"

class MapScene;
class QGraphicsRectItem;
class SubZone;

// Input of the trigger layer: outlines the tile under the mouse and reports the clicks on the
// subzone tiles and Escape through the scene signals (TriggerManager decides what they mean)
class TriggerTool: public MapTool {
public:
    TriggerTool(MapScene& scene, const SubZone& subZone);

    void mousePress(QPoint tile, Qt::MouseButton button) override;
    void mouseMove(QPoint tile, Qt::MouseButtons buttons) override;
    bool keyPress(int key) override;
    void deactivate() override;

private:
    MapScene& m_scene;
    const SubZone& m_subZone;
    QGraphicsRectItem* m_hoverOutline;  // Owned by the scene
};

#endif  // TRIGGER_TOOL_H
