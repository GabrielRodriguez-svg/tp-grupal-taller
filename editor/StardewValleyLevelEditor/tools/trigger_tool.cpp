#include "tools/trigger_tool.h"

#include <QColor>
#include <QGraphicsRectItem>
#include <QPen>
#include <QRect>

#include "core/grid.h"
#include "model/sub_zone.h"
#include "scene/map_scene.h"

namespace {
const QColor HOVER_OUTLINE_COLOR(Qt::white);
}  // namespace

TriggerTool::TriggerTool(MapScene& scene, const SubZone& subZone):
        m_scene(scene), m_subZone(subZone), m_hoverOutline(new QGraphicsRectItem()) {
    m_hoverOutline->setRect(Grid::tileAreaToScene(QRect(0, 0, 1, 1)));
    m_hoverOutline->setPen(QPen(HOVER_OUTLINE_COLOR, 1));
    m_hoverOutline->setBrush(Qt::NoBrush);
    m_hoverOutline->setZValue(ZOrder::TOOL_OUTLINE);
    m_hoverOutline->setAcceptedMouseButtons(Qt::NoButton);
    m_hoverOutline->hide();
    scene.addItem(m_hoverOutline);
}

void TriggerTool::mousePress(QPoint tile, Qt::MouseButton button) {
    if (m_subZone.contains(tile)) {
        emit m_scene.tileClicked(tile, button);
    }
}

void TriggerTool::mouseMove(QPoint tile, Qt::MouseButtons buttons) {
    Q_UNUSED(buttons);  // Silence unused parameter warning
    if (!m_subZone.contains(tile)) {
        m_hoverOutline->hide();
        return;
    }
    m_hoverOutline->setPos(Grid::tileToScene(tile));
    m_hoverOutline->show();
}

bool TriggerTool::keyPress(int key) {
    if (key != Qt::Key_Escape) {
        return false;
    }
    emit m_scene.cancelRequested();
    return true;
}

void TriggerTool::deactivate() { m_hoverOutline->hide(); }
