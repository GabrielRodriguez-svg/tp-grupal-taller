#include "tools/area_selection_tool.h"

#include <QFont>
#include <QGraphicsRectItem>
#include <QGraphicsScene>
#include <QGraphicsTextItem>
#include <QPen>
#include <cmath>

#include "core/editor_config.h"

AreaSelectionTool::AreaSelectionTool(QGraphicsScene* scene):
        QObject(scene),
        m_scene(scene),
        m_isActive(false),
        m_isDragging(false),
        m_outline(nullptr),
        m_labelBackground(nullptr),
        m_label(nullptr) {}

void AreaSelectionTool::beginSelection(const QString& label, const QColor& color,
                                       const QSize& requiredSize) {
    cancelSelection();

    m_isActive = true;
    m_requiredSize = requiredSize;
    m_labelText = label;
    m_color = color;

    m_outline = m_scene->addRect(QRectF(), QPen(color, 2), Qt::NoBrush);

    m_labelBackground = m_scene->addRect(QRectF(), Qt::NoPen, QColor(25, 25, 25, 190));

    m_label = m_scene->addText(label, QFont("Arial", 6));
    m_label->setDefaultTextColor(Qt::white);

    m_label->setZValue(9002);
    m_labelBackground->setZValue(9001);
    m_outline->setZValue(9000);

    m_labelBackground->setAcceptedMouseButtons(Qt::NoButton);
    m_outline->setAcceptedMouseButtons(Qt::NoButton);
    m_label->setAcceptedMouseButtons(Qt::NoButton);
}

void AreaSelectionTool::cancelSelection() {
    m_isActive = false;
    m_isDragging = false;
    m_requiredSize = QSize();
    destroyPreview();
}

void AreaSelectionTool::hidePreview() {
    if (m_outline) {
        m_outline->hide();
        m_labelBackground->hide();
        m_label->hide();
    }
}

bool AreaSelectionTool::handleMousePress(const QPointF& scenePosition, Qt::MouseButton button) {
    if (!m_isActive) {
        return false;
    }
    if (button == Qt::RightButton) {
        emit selectionCancelled();
        return true;
    }
    if (button != Qt::LeftButton) {
        return true;
    }

    const QPoint position = gridPosition(scenePosition, false);
    if (isValidArea(QRect(position, QSize(1, 1)))) {
        m_selectionStart = position;
        m_isDragging = true;
        updatePreview(QRect(position, QSize(1, 1)), true);
    }
    return true;
}

bool AreaSelectionTool::handleMouseMove(const QPointF& scenePosition, Qt::MouseButtons buttons) {
    if (!m_isActive) {
        return false;
    }

    const QPoint position = gridPosition(scenePosition, true);
    const QRect area = selectionArea(position);
    updatePreview(area, isValidArea(area));
    if (buttons & Qt::LeftButton) {
        m_isDragging = true;
    }
    return true;
}

bool AreaSelectionTool::handleMouseRelease(const QPointF& scenePosition, Qt::MouseButton button) {
    if (!m_isActive || button != Qt::LeftButton || !m_isDragging) {
        return m_isActive;
    }

    const QRect area = selectionArea(gridPosition(scenePosition, true));
    const bool valid = isValidArea(area);
    m_isDragging = false;
    updatePreview(area, valid);
    if (valid) {
        cancelSelection();
        emit areaSelected(area);
    }
    return true;
}

bool AreaSelectionTool::handleKeyPress(int key) {
    if (!m_isActive || key != Qt::Key_Escape) {
        return false;
    }
    emit selectionCancelled();
    return true;
}

QPoint AreaSelectionTool::gridPosition(const QPointF& scenePosition, bool clampToMap) const {
    int gridX = static_cast<int>(std::floor(scenePosition.x() / EditorConfig::TILE_SIZE));
    int gridY = static_cast<int>(std::floor(scenePosition.y() / EditorConfig::TILE_SIZE));
    if (clampToMap) {
        gridX = qBound(0, gridX, EditorConfig::MAP_WIDTH - 1);
        gridY = qBound(0, gridY, EditorConfig::MAP_HEIGHT - 1);
    }
    return QPoint(gridX, gridY);
}

QRect AreaSelectionTool::selectionArea(const QPoint& end) const {
    if (!m_isDragging) {
        const QSize size = hasFixedSize() ? m_requiredSize : QSize(1, 1);
        return QRect(end, size);
    }
    return QRect(m_selectionStart, end).normalized();
}

bool AreaSelectionTool::hasFixedSize() const {
    return m_requiredSize.width() > 0 && m_requiredSize.height() > 0;
}

bool AreaSelectionTool::isValidArea(const QRect& area) const {
    if (area.isEmpty() || area.x() < 0 || area.y() < 0 ||
        area.x() + area.width() > EditorConfig::MAP_WIDTH ||
        area.y() + area.height() > EditorConfig::MAP_HEIGHT) {
        return false;
    }
    return !hasFixedSize() || area.size() == m_requiredSize;
}

void AreaSelectionTool::updatePreview(const QRect& area, bool valid) {
    if (!m_outline) {
        return;
    }

    const QColor color = valid ? m_color : QColor(230, 40, 40);
    const QRectF sceneRect(area.x() * EditorConfig::TILE_SIZE, area.y() * EditorConfig::TILE_SIZE,
                           area.width() * EditorConfig::TILE_SIZE,
                           area.height() * EditorConfig::TILE_SIZE);
    const QRectF textBounds = m_label->boundingRect();
    const QPointF textPosition(sceneRect.center().x() - textBounds.width() / 2,
                               sceneRect.center().y() - textBounds.height() / 2);

    m_outline->setPen(QPen(color, 2));
    m_outline->setRect(sceneRect);
    m_labelBackground->setRect(QRectF(textPosition, textBounds.size()).adjusted(-3, -2, 3, 2));

    m_label->setPlainText(m_labelText);
    m_label->setPos(textPosition);

    m_outline->show();
    m_labelBackground->show();
    m_label->show();
}

void AreaSelectionTool::destroyPreview() {
    if (m_outline) {
        m_scene->removeItem(m_outline);
        delete m_outline;
        m_outline = nullptr;
    }
    if (m_labelBackground) {
        m_scene->removeItem(m_labelBackground);
        delete m_labelBackground;
        m_labelBackground = nullptr;
    }
    if (m_label) {
        m_scene->removeItem(m_label);
        delete m_label;
        m_label = nullptr;
    }
}
