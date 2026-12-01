#ifndef SUB_ZONE_DRAWER_H
#define SUB_ZONE_DRAWER_H

#include <QEasingCurve>
#include <QHash>
#include <QList>
#include <QObject>
#include <QPair>
#include <QRect>
#include <optional>

#include "core/zone_type.h"

class MapDocument;
class QEvent;
class QGraphicsOpacityEffect;
class QParallelAnimationGroup;
class QPropertyAnimation;
class QPushButton;
class QScrollArea;
class QTimer;
class QVBoxLayout;
class QWidget;

// The drawer that pops up over a zone button: lists the subzones of that zone (select it, add a
// trigger towards it, ...) and has a button to add one.
class SubZoneDrawer: public QObject {
    Q_OBJECT

public:
    // The widgets of main_window.ui it drives
    struct Widgets {
        QWidget* drawer;
        QScrollArea* scrollArea;  // Scrolls the rows when they don't fit
        QWidget* rowsWidget;      // Where the subzone rows go (buttons and so)
        QVBoxLayout* drawerLayout;
        QPushButton* addSubZoneButton;
        QWidget* container;  // The drawer is placed above the zone button, inside this widget
        QList<QPair<QPushButton*, ZoneType>> zoneButtons;
    };

    SubZoneDrawer(const MapDocument& document, const Widgets& widgets, QObject* parent = nullptr);

    void hide();
    void refresh();                                       // The subzones of the map changed
    void setActiveSubZone(ZoneType zone, int subZoneId);  // Marks the subzone being edited
    void updateGeometry();                                // The window was resized

signals:
    void subZoneSelected(ZoneType zone, int subZoneId);
    // A trigger from the active subzone towards this one
    void triggerRequested(ZoneType zone, int subZoneId);
    void addSubZoneRequested(ZoneType zone);
    void dimensionsRequested(ZoneType zone, int subZoneId);
    void deleteRequested(ZoneType zone, int subZoneId);

protected:
    // Hovering a zone button opens the drawer, leaving it (and the drawer) closes it
    bool eventFilter(QObject* watched, QEvent* event) override;

private:
    void show(ZoneType zone);
    // Slides the drawer from where it is to `geometry` while fading it to `opacity`
    void animateTo(const QRect& geometry, qreal opacity, int durationMs, QEasingCurve::Type easing);
    void stopAnimation();  // Leaves the drawer where it is, fully visible (full opacity)
    void hideIfPointerOutside();
    void populate(ZoneType zone);
    void addRow(ZoneType zone, int subZoneId);
    QRect geometryFor(ZoneType zone) const;
    QPushButton* zoneButton(ZoneType zone) const;
    bool isDrawerWidget(const QObject* object) const;

    const MapDocument& m_document;
    Widgets m_widgets;
    QGraphicsOpacityEffect* m_opacity;  // Only enabled while animating
    QPropertyAnimation* m_slide;
    QPropertyAnimation* m_fade;
    QParallelAnimationGroup* m_animation;  // Slide and fade together
    QTimer* m_closeTimer;
    std::optional<ZoneType> m_zone;  // The zone whose subzones are listed
    bool m_isOpen;
    QHash<int, QPushButton*> m_selectButtons;  // Subzone id -> its select button in the drawer

    std::optional<ZoneType> m_activeZone;
    int m_activeSubZoneId;
};

#endif  // SUB_ZONE_DRAWER_H
