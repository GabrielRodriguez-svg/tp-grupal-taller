#ifndef BRUSH_STATE_H
#define BRUSH_STATE_H

#include <QObject>

#include "tools/brush.h"

// The one brush of the editor window, shared by every scene
class BrushState: public QObject {
    Q_OBJECT

public:
    explicit BrushState(QObject* parent = nullptr);

    const Brush& brush() const;
    void setBrush(const Brush& brush);

signals:
    void changed();

private:
    Brush m_brush;
};

#endif  // BRUSH_STATE_H
