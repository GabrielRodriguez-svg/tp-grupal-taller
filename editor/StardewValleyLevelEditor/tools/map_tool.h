#ifndef MAP_TOOL_H
#define MAP_TOOL_H

#include <QPoint>
#include <Qt>

// What the mouse and keyboard do over a MapScene. The scene keeps one tool per mode and sends the
// input only to the active one
class MapTool {
public:
    virtual ~MapTool() = default;

    // Press one mouse button over a tile (left click, right click, middle click)
    virtual void mousePress(QPoint tile, Qt::MouseButton button) = 0;
    // Hover (no buttons) and drag. Also called to refresh the preview when something changed
    virtual void mouseMove(QPoint tile, Qt::MouseButtons buttons) = 0;
    // Returns true if the tool used the key
    virtual bool keyPress(int key) {
        Q_UNUSED(key);  // Silence unused parameter warning
        return false;
    }
    // The tool stops being used (another mode or the mouse left the map): hide its preview
    virtual void deactivate() = 0;
};

#endif  // MAP_TOOL_H
