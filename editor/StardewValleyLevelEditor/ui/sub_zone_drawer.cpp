#include "ui/sub_zone_drawer.h"

#include <QBoxLayout>
#include <QCursor>
#include <QEvent>
#include <QGraphicsOpacityEffect>
#include <QLayoutItem>
#include <QParallelAnimationGroup>
#include <QPoint>
#include <QPropertyAnimation>
#include <QPushButton>
#include <QScrollArea>
#include <QScrollBar>
#include <QSizePolicy>
#include <QString>
#include <QTimer>
#include <QVBoxLayout>
#include <QWidget>
#include <algorithm>
#include <memory>
#include <vector>

#include "model/map_document.h"
#include "model/sub_zone.h"

namespace {
constexpr int ROW_HEIGHT = 64;
constexpr int ROW_SPACING = 4;
constexpr int SMALL_BUTTON_SIZE = 30;  // Trigger and dimensions buttons
constexpr int SLIDE_OFFSET = 18;       // How far below its place the drawer starts and ends
// Closing is a bit faster than opening, so the drawer gets out of the way
constexpr int OPEN_DURATION_MS = 180;
constexpr int CLOSE_DURATION_MS = 130;
// Time to move the mouse from the zone button to the drawer before it closes
constexpr int CLOSE_DELAY_MS = 160;
constexpr int BUTTON_OVERLAP = 4;  // The drawer covers the top of the zone button a little
}  // namespace

SubZoneDrawer::SubZoneDrawer(const MapDocument& document, const Widgets& widgets, QObject* parent):
        QObject(parent),
        m_document(document),
        m_widgets(widgets),
        m_opacity(new QGraphicsOpacityEffect()),
        m_slide(new QPropertyAnimation(widgets.drawer, "geometry")),
        m_fade(new QPropertyAnimation(m_opacity, "opacity")),
        m_animation(new QParallelAnimationGroup(this)),
        m_closeTimer(new QTimer(this)),
        m_isOpen(false),
        m_activeSubZoneId(-1) {
    m_widgets.drawer->hide();
    // The list only scrolls up and down: when the rows don't fit, the drawer gets wider instead
    m_widgets.scrollArea->setHorizontalScrollBarPolicy(Qt::ScrollBarAlwaysOff);

    // While the effect is enabled the drawer is drawn to an image first and then faded, so it is
    // only enabled during the animation: once open, the drawer looks exactly as without it
    m_opacity->setEnabled(false);
    m_widgets.drawer->setGraphicsEffect(m_opacity);
    m_animation->addAnimation(m_slide);
    m_animation->addAnimation(m_fade);
    connect(m_animation, &QParallelAnimationGroup::finished, this, [this]() {
        if (m_isOpen) {
            m_opacity->setEnabled(false);
        } else {
            m_widgets.drawer->hide();  // Already invisible, so it doesn't vanish at once
        }
    });

    m_closeTimer->setSingleShot(true);
    m_closeTimer->setInterval(CLOSE_DELAY_MS);
    connect(m_closeTimer, &QTimer::timeout, this, &SubZoneDrawer::hideIfPointerOutside);

    connect(m_widgets.addSubZoneButton, &QPushButton::clicked, this, [this]() {
        if (m_zone) {
            emit addSubZoneRequested(*m_zone);
        }
    });

    m_widgets.drawer->installEventFilter(this);
    m_widgets.rowsWidget->installEventFilter(this);
    m_widgets.addSubZoneButton->installEventFilter(this);
    for (const QPair<QPushButton*, ZoneType>& zoneButton: m_widgets.zoneButtons) {
        zoneButton.first->installEventFilter(this);
    }
}

void SubZoneDrawer::hide() {
    m_closeTimer->stop();
    if (!m_widgets.drawer->isVisible()) {
        m_isOpen = false;
        return;
    }

    m_isOpen = false;
    // It speeds up while leaving (InCubic), instead of slowing down and then vanishing
    animateTo(m_widgets.drawer->geometry().translated(0, SLIDE_OFFSET), 0.0, CLOSE_DURATION_MS,
              QEasingCurve::InCubic);
}

void SubZoneDrawer::refresh() {
    if (m_zone) {
        populate(*m_zone);
    }
}

void SubZoneDrawer::setActiveSubZone(ZoneType zone, int subZoneId) {
    m_activeZone = zone;
    m_activeSubZoneId = subZoneId;
    for (auto it = m_selectButtons.begin(); it != m_selectButtons.end(); ++it) {
        it.value()->setChecked(m_zone == zone && it.key() == subZoneId);
    }
}

void SubZoneDrawer::updateGeometry() {
    if (m_isOpen && m_zone) {
        stopAnimation();
        m_widgets.drawer->setGeometry(geometryFor(*m_zone));
    }
}

bool SubZoneDrawer::eventFilter(QObject* watched, QEvent* event) {
    const bool isEnter = event->type() == QEvent::Enter;
    const bool isLeave = event->type() == QEvent::Leave;
    if (!isEnter && !isLeave) {
        return QObject::eventFilter(watched, event);
    }

    const auto hoveredZoneButton =
            std::find_if(m_widgets.zoneButtons.cbegin(), m_widgets.zoneButtons.cend(),
                         [watched](const QPair<QPushButton*, ZoneType>& zoneButton) {
                             return zoneButton.first == watched;
                         });
    if (hoveredZoneButton != m_widgets.zoneButtons.cend()) {
        if (isEnter) {
            show(hoveredZoneButton->second);
        } else {
            m_closeTimer->start();
        }
    } else if (isDrawerWidget(watched)) {
        // Inside the drawer it stays open
        if (isEnter) {
            m_closeTimer->stop();
        } else {
            m_closeTimer->start();
        }
    }
    return QObject::eventFilter(watched, event);
}

void SubZoneDrawer::show(ZoneType zone) {
    m_closeTimer->stop();
    // Already showing this zone: the rows are up to date (refresh rebuilds them when they change).
    // Rebuilding them on every hover would delete the widgets right under the mouse
    if (m_isOpen && m_zone == zone) {
        return;
    }
    populate(zone);

    QWidget* drawer = m_widgets.drawer;
    m_zone = zone;

    // A hidden drawer comes from a bit below and invisible. One that is still closing goes back
    // from where it is
    const QRect targetGeometry = geometryFor(zone);
    if (!drawer->isVisible()) {
        m_animation->stop();
        m_opacity->setOpacity(0.0);
        drawer->setGeometry(targetGeometry.translated(0, SLIDE_OFFSET));
    }

    m_isOpen = true;
    drawer->show();
    drawer->raise();
    // It lands softly in its place (OutCubic)
    animateTo(targetGeometry, 1.0, OPEN_DURATION_MS, QEasingCurve::OutCubic);
}

void SubZoneDrawer::animateTo(const QRect& geometry, qreal opacity, int durationMs,
                              QEasingCurve::Type easing) {
    m_animation->stop();
    m_opacity->setEnabled(true);

    m_slide->setStartValue(m_widgets.drawer->geometry());
    m_slide->setEndValue(geometry);
    m_fade->setStartValue(m_opacity->opacity());
    m_fade->setEndValue(opacity);
    for (QPropertyAnimation* animation: {m_slide, m_fade}) {
        animation->setDuration(durationMs);
        animation->setEasingCurve(easing);
    }
    m_animation->start();
}

void SubZoneDrawer::stopAnimation() {
    m_animation->stop();
    m_opacity->setOpacity(1.0);
    m_opacity->setEnabled(false);
}

void SubZoneDrawer::hideIfPointerOutside() {
    if (!m_isOpen) {
        return;
    }

    const QPoint cursorPosition = QCursor::pos();
    if (m_widgets.drawer->rect().contains(m_widgets.drawer->mapFromGlobal(cursorPosition))) {
        return;
    }

    // The mouse went to another zone button: show that zone instead
    for (const QPair<QPushButton*, ZoneType>& zoneButton: m_widgets.zoneButtons) {
        QPushButton* button = zoneButton.first;
        if (button->rect().contains(button->mapFromGlobal(cursorPosition))) {
            show(zoneButton.second);
            return;
        }
    }

    hide();
}

void SubZoneDrawer::populate(ZoneType zone) {
    QLayout* layout = m_widgets.rowsWidget->layout();
    while (QLayoutItem* item = layout->takeAt(0)) {
        // The old rows may still be under the mouse, with Qt about to send them mouse or hover
        // events. deleteLater frees them once those events are done (a plain delete crashed)
        if (QWidget* row = item->widget()) {
            row->hide();
            row->deleteLater();
        }
        delete item;
    }
    m_selectButtons.clear();

    // The last subzone goes on top, the closest to the zone button is the first one
    const std::vector<std::unique_ptr<SubZone>>& subZones = m_document.zone(zone).subZones();
    for (auto it = subZones.rbegin(); it != subZones.rend(); ++it) {
        addRow(zone, (*it)->id());
    }

    // One row per subzone plus the add button, up to half the window
    const int subZoneCount = static_cast<int>(subZones.size());
    const QMargins margins = m_widgets.drawerLayout->contentsMargins();
    const int height = (subZoneCount + 1) * ROW_HEIGHT + subZoneCount * layout->spacing() +
                       margins.top() + margins.bottom() + m_widgets.drawerLayout->spacing();
    const int drawerHeight = qMin(height, m_widgets.drawer->window()->height() / 2);
    m_widgets.drawer->setFixedHeight(drawerHeight);

    // If the rows don't fit they scroll, and the scroll bar takes width from them: the drawer gets
    // wider by the bar so the rows keep the width of the zone button
    const int rowsHeight =
            subZoneCount * ROW_HEIGHT + qMax(0, subZoneCount - 1) * layout->spacing();
    const int frameHeight = m_widgets.drawer->height() - m_widgets.drawer->contentsRect().height();
    const int visibleRowsHeight = drawerHeight - frameHeight - margins.top() - margins.bottom() -
                                  m_widgets.addSubZoneButton->minimumHeight() -
                                  m_widgets.drawerLayout->spacing();
    const int scrollBarWidth =
            rowsHeight > visibleRowsHeight ?
                    m_widgets.scrollArea->verticalScrollBar()->sizeHint().width() :
                    0;
    m_widgets.drawer->setFixedWidth(zoneButton(zone)->width() + scrollBarWidth);

    if (m_isOpen && m_zone == zone) {
        // If it is still opening, the animation goes to the new place instead of the old one
        if (m_animation->state() == QAbstractAnimation::Running) {
            m_slide->setEndValue(geometryFor(zone));
        } else {
            m_widgets.drawer->setGeometry(geometryFor(zone));
        }
    }
}

void SubZoneDrawer::addRow(ZoneType zone, int subZoneId) {
    const QString subZoneName = subZoneDisplayName(zone, subZoneId);
    QWidget* row = new QWidget(m_widgets.rowsWidget);
    QHBoxLayout* rowLayout = new QHBoxLayout(row);
    rowLayout->setContentsMargins(0, 0, 0, 0);
    rowLayout->setSpacing(ROW_SPACING);

    // Select button
    QPushButton* selectButton = new QPushButton(QString("Subzona %1").arg(subZoneId), row);
    selectButton->setCheckable(true);
    selectButton->setFixedHeight(ROW_HEIGHT);
    selectButton->setProperty("class", "HomesteadButton");
    selectButton->setStyleSheet("font-size: 10pt;");
    selectButton->setChecked(m_activeZone == zone && m_activeSubZoneId == subZoneId);
    connect(selectButton, &QPushButton::clicked, this,
            [this, zone, subZoneId]() { emit subZoneSelected(zone, subZoneId); });
    rowLayout->addWidget(selectButton, 1);
    m_selectButtons.insert(subZoneId, selectButton);

    // Trigger and dimensions buttons, one above the other
    QVBoxLayout* smallButtonsLayout = new QVBoxLayout();
    smallButtonsLayout->setSpacing(ROW_SPACING);
    smallButtonsLayout->setContentsMargins(0, 0, 0, 0);
    smallButtonsLayout->setAlignment(Qt::AlignCenter);

    QPushButton* triggerButton = new QPushButton(row);
    triggerButton->setFixedSize(SMALL_BUTTON_SIZE, SMALL_BUTTON_SIZE);
    triggerButton->setProperty("class", "EntryTriggerButton");
    triggerButton->setToolTip(
            QString("Crear trigger desde la subzona activa hacia %1").arg(subZoneName));
    triggerButton->setAccessibleName(triggerButton->toolTip());
    connect(triggerButton, &QPushButton::clicked, this,
            [this, zone, subZoneId]() { emit triggerRequested(zone, subZoneId); });
    smallButtonsLayout->addWidget(triggerButton);

    QPushButton* dimensionsButton = new QPushButton(row);
    dimensionsButton->setFixedSize(SMALL_BUTTON_SIZE, SMALL_BUTTON_SIZE);
    dimensionsButton->setProperty("class", "DimensionsButton");
    dimensionsButton->setToolTip(QString("Modificar dimensiones de %1").arg(subZoneName));
    dimensionsButton->setAccessibleName(dimensionsButton->toolTip());
    connect(dimensionsButton, &QPushButton::clicked, this,
            [this, zone, subZoneId]() { emit dimensionsRequested(zone, subZoneId); });
    smallButtonsLayout->addWidget(dimensionsButton);

    QHBoxLayout* sideButtonsLayout = new QHBoxLayout();
    sideButtonsLayout->setSpacing(ROW_SPACING);
    sideButtonsLayout->setContentsMargins(0, 0, 0, 0);
    sideButtonsLayout->addLayout(smallButtonsLayout);

    QPushButton* deleteButton = new QPushButton(row);
    deleteButton->setFixedHeight(ROW_HEIGHT);
    deleteButton->setSizePolicy(QSizePolicy::Fixed, QSizePolicy::Expanding);
    deleteButton->setProperty("class", "DeleteButton");
    deleteButton->setToolTip(QString("Eliminar %1").arg(subZoneName));
    deleteButton->setAccessibleName(deleteButton->toolTip());
    connect(deleteButton, &QPushButton::clicked, this,
            [this, zone, subZoneId]() { emit deleteRequested(zone, subZoneId); });
    sideButtonsLayout->addWidget(deleteButton);

    rowLayout->addLayout(sideButtonsLayout);
    m_widgets.rowsWidget->layout()->addWidget(row);
}

QRect SubZoneDrawer::geometryFor(ZoneType zone) const {
    const QWidget* container = m_widgets.container;
    const QPushButton* button = zoneButton(zone);
    const QPoint buttonTopLeft = button->mapTo(container, QPoint(0, 0));
    const QSize drawerSize = m_widgets.drawer->size();

    int x = buttonTopLeft.x() + (button->width() - drawerSize.width()) / 2;
    x = qBound(0, x, qMax(0, container->width() - drawerSize.width()));
    const int y = qMax(0, buttonTopLeft.y() - drawerSize.height() + BUTTON_OVERLAP);
    return QRect(QPoint(x, y), drawerSize);
}

QPushButton* SubZoneDrawer::zoneButton(ZoneType zone) const {
    const auto found = std::find_if(m_widgets.zoneButtons.cbegin(), m_widgets.zoneButtons.cend(),
                                    [zone](const QPair<QPushButton*, ZoneType>& zoneButton) {
                                        return zoneButton.second == zone;
                                    });
    return found != m_widgets.zoneButtons.cend() ? found->first : nullptr;
}

bool SubZoneDrawer::isDrawerWidget(const QObject* object) const {
    return object == m_widgets.drawer || object == m_widgets.rowsWidget ||
           object == m_widgets.addSubZoneButton;
}
