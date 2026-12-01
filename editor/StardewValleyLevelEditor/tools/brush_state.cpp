#include "tools/brush_state.h"

BrushState::BrushState(QObject* parent): QObject(parent) {}

const Brush& BrushState::brush() const { return m_brush; }

void BrushState::setBrush(const Brush& brush) {
    m_brush = brush;
    emit changed();
}
