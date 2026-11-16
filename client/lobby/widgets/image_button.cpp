#include "lobby/widgets/image_button.h"

#include <QColor>
#include <QFont>
#include <QImage>
#include <QPainter>

namespace {
const QColor TEXT_COLOR(0x6B, 0x24, 0x10);
constexpr int TEXT_HEIGHT_PERCENT = 38;
constexpr int HOVER_BRIGHTNESS = 50;
constexpr double DISABLED_OPACITY = 0.6;
}  // namespace

ImageButton::ImageButton(const QString& sprite_path, const QString& label, QWidget* parent):
        QAbstractButton(parent), normal(sprite_path), hover(normal) {
    setText(label);
    setAttribute(Qt::WA_Hover);
    setCursor(Qt::PointingHandCursor);

    if (!normal.isNull()) {
        QImage image = normal.toImage().convertToFormat(QImage::Format_ARGB32_Premultiplied);
        QPainter painter(&image);
        painter.setCompositionMode(QPainter::CompositionMode_SourceAtop);
        painter.fillRect(image.rect(), QColor(255, 255, 255, HOVER_BRIGHTNESS));
        painter.end();
        hover = QPixmap::fromImage(image);
    }
}

void ImageButton::paintEvent(QPaintEvent* /* event */) {
    QPainter painter(this);
    painter.setRenderHint(QPainter::SmoothPixmapTransform);
    painter.setRenderHint(QPainter::TextAntialiasing);
    if (!isEnabled()) {
        painter.setOpacity(DISABLED_OPACITY);
    }

    const bool show_hover = underMouse() && isEnabled();
    painter.drawPixmap(rect(), show_hover ? hover : normal);

    QFont label_font = font();
    label_font.setBold(QFont::Bold);
    label_font.setPixelSize(height() * TEXT_HEIGHT_PERCENT / 100);
    painter.setFont(label_font);
    painter.setPen(TEXT_COLOR);
    painter.drawText(rect(), Qt::AlignCenter, text());
}
