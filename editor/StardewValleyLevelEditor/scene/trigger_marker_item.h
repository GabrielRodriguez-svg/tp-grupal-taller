#ifndef TRIGGER_MARKER_ITEM_H
#define TRIGGER_MARKER_ITEM_H

#include <QColor>
#include <QGraphicsRectItem>
#include <QPoint>
#include <QString>

// Marks one tile of a trigger in the map: filled with the trigger color and with the label as a
// tooltip
class TriggerMarkerItem: public QGraphicsRectItem {
public:
    static constexpr qreal Z_VALUE = 9000;  // Above every tile layer, below the brush preview
    static constexpr int FILL_ALPHA = 110;
    static constexpr int OUTLINE_WIDTH = 2;

    TriggerMarkerItem(QPoint tile, const QColor& color, const QString& label);
};

#endif  // TRIGGER_MARKER_ITEM_H
