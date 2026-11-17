#include "lobby/widgets/character_preview.h"

#include <QPainter>

#include "lobby/widgets/character_renderer.h"

namespace {
constexpr int PREVIEW_SCALE = 5;
constexpr int FRAME_BORDER = 24;
}  // namespace

CharacterPreview::CharacterPreview(const CharacterRenderer& renderer, QWidget* parent):
        QFrame(parent), renderer(renderer), background(":/background.png") {
    setObjectName("previewFrame");
}

void CharacterPreview::set_appearance(const Appearance& appearance) {
    character = renderer.render(appearance)
                        .scaled(CharacterRenderer::WIDTH * PREVIEW_SCALE,
                                CharacterRenderer::HEIGHT * PREVIEW_SCALE, Qt::IgnoreAspectRatio,
                                Qt::FastTransformation);
    update();
}

QRect CharacterPreview::inner_rect() const {
    return rect().adjusted(FRAME_BORDER, FRAME_BORDER, -FRAME_BORDER, -FRAME_BORDER);
}

void CharacterPreview::rebuild_backdrop() {
    const QSize size = inner_rect().size();
    if (background.isNull() || size.isEmpty()) {
        backdrop = QPixmap();
        return;
    }
    const QPixmap scaled =
            background.scaled(size, Qt::KeepAspectRatioByExpanding, Qt::SmoothTransformation);
    backdrop = scaled.copy((scaled.width() - size.width()) / 2,
                           (scaled.height() - size.height()) / 2, size.width(), size.height());
}

void CharacterPreview::resizeEvent(QResizeEvent* event) {
    QFrame::resizeEvent(event);
    rebuild_backdrop();
}

void CharacterPreview::paintEvent(QPaintEvent* event) {
    QFrame::paintEvent(event);

    QPainter painter(this);
    const QRect inner = inner_rect();
    painter.setClipRect(inner);
    if (!backdrop.isNull()) {
        painter.drawPixmap(inner.topLeft(), backdrop);
    }
    painter.drawPixmap(inner.x() + (inner.width() - character.width()) / 2,
                       inner.y() + (inner.height() - character.height()) / 2, character);
}
