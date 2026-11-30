#include "scene/trigger_marker_item.h"

#include <QBrush>
#include <QPen>
#include <QRect>

#include "core/grid.h"

TriggerMarkerItem::TriggerMarkerItem(QPoint tile, const QColor& color, const QString& label):
        QGraphicsRectItem(Grid::tileAreaToScene(QRect(tile, QSize(1, 1)))) {
    QColor fillColor = color;
    fillColor.setAlpha(FILL_ALPHA);
    setBrush(fillColor);
    setPen(QPen(color, OUTLINE_WIDTH));
    setToolTip(label);
    setZValue(Z_VALUE);
    setAcceptedMouseButtons(Qt::NoButton);
}
