#ifndef AREA_SELECTION_TOOL_H
#define AREA_SELECTION_TOOL_H

#include <QColor>
#include <QObject>
#include <QPoint>
#include <QPointF>
#include <QRect>
#include <QSize>
#include <QString>

class QGraphicsRectItem;
class QGraphicsScene;
class QGraphicsTextItem;

class AreaSelectionTool: public QObject {
    Q_OBJECT

public:
    explicit AreaSelectionTool(QGraphicsScene* scene);

    void beginSelection(const QString& label, const QColor& color,
                        const QSize& requiredSize = QSize());
    void cancelSelection();
    void hidePreview();
    bool handleMousePress(const QPointF& scenePosition, Qt::MouseButton button);
    bool handleMouseMove(const QPointF& scenePosition, Qt::MouseButtons buttons);
    bool handleMouseRelease(const QPointF& scenePosition, Qt::MouseButton button);
    bool handleKeyPress(int key);

signals:
    void areaSelected(const QRect& area);
    void selectionCancelled();

private:
    QGraphicsScene* m_scene;
    bool m_isActive;
    bool m_isDragging;
    QPoint m_selectionStart;
    QSize m_requiredSize;
    QString m_labelText;
    QColor m_color;
    QGraphicsRectItem* m_outline;
    QGraphicsRectItem* m_labelBackground;
    QGraphicsTextItem* m_label;

    QPoint gridPosition(const QPointF& scenePosition, bool clampToMap) const;
    QRect selectionArea(const QPoint& end) const;
    bool hasFixedSize() const;
    bool isValidArea(const QRect& area) const;
    void updatePreview(const QRect& area, bool valid);
    void destroyPreview();
};

#endif  // AREA_SELECTION_TOOL_H
