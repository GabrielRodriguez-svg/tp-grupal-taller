#ifndef MAP_VIEW_H
#define MAP_VIEW_H

#include <QGraphicsView>
#include <QPoint>

class MapScene;
class QEvent;
class QMouseEvent;
class QWheelEvent;

// The camera over the map: shows ONE MapScene at a time (the active subzone) and handles how it is
// looked at (zoom with the wheel or the buttons, panning with the middle button). Changing subzone
// only changes the scene it shows. What is drawn and edited lives in MapScene
// It's the `mapView` of main_window.ui (promoted from QGraphicsView)
class MapView: public QGraphicsView {
    Q_OBJECT

public:
    explicit MapView(QWidget* parent = nullptr);

    int zoomPercent() const;
    // Zooms keeping `anchor` (a point of the viewport) over the same place of the map
    void setZoomPercent(int zoomPercent, QPoint anchor);
    void setZoomPercent(int zoomPercent);  // Anchored at the center of the viewport
    void zoomBy(int steps);
    void centerOnMap();

signals:
    void zoomChanged(int zoomPercent);

protected:
    void wheelEvent(QWheelEvent* event) override;
    void mousePressEvent(QMouseEvent* event) override;
    void mouseMoveEvent(QMouseEvent* event) override;
    void mouseReleaseEvent(QMouseEvent* event) override;
    bool viewportEvent(QEvent* event) override;

private:
    static constexpr int MIN_ZOOM_PERCENT = 25;
    static constexpr int MAX_ZOOM_PERCENT = 400;
    static constexpr int ZOOM_STEP_PERCENT = 10;
    static constexpr int WHEEL_STEP_DELTA = 120;  // Arbitrary

    int m_zoomPercent;
    int m_pendingWheelDelta;  // Wheel movement that didn't reach a whole step yet
    bool m_isPanning;
    QPoint m_lastPanPosition;

    MapScene* mapScene() const;  // The scene being shown (nullptr if none)
    QPoint viewportCenter() const;
};

#endif  // MAP_VIEW_H
