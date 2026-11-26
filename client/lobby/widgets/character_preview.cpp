#include "lobby/widgets/character_preview.h"

#include <QPainter>
#include <algorithm>

#include "lobby/widgets/character_renderer.h"

namespace {
constexpr int FRAME_BORDER = 12;
}  // namespace

CharacterPreview::CharacterPreview(const CharacterRenderer& renderer, QWidget* parent):
        QFrame(parent), renderer(renderer), background(":/character_background.png"), character() {}

void CharacterPreview::set_appearance(const Appearance& appearance) {
    character = renderer.render(appearance);
    update();
}

QRect CharacterPreview::inner_rect() const {
    return rect().adjusted(FRAME_BORDER, FRAME_BORDER, -FRAME_BORDER, -FRAME_BORDER);
}

void CharacterPreview::paintEvent(QPaintEvent* /* event */) {
    QPainter painter(this);
    painter.drawPixmap(rect(), background);

    const QRect inner = inner_rect();
    painter.setClipRect(inner);

    const int scale = std::max(1, inner.height() / CharacterRenderer::HEIGHT);
    const int width = character.width() * scale;
    const int height = character.height() * scale;
    painter.drawPixmap(QRect(inner.x() + (inner.width() - width) / 2,
                             inner.y() + (inner.height() - height) / 2, width, height),
                       character);
}
