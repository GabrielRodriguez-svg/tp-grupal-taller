#include "lobby/widgets/color_selector.h"

#include <QHBoxLayout>
#include <QLabel>
#include <QSlider>
#include <QVBoxLayout>
#include <algorithm>

namespace {
constexpr int COLOR_TITLE_WIDTH = 170;
constexpr int SLIDER_WIDTH = 174;
constexpr int SLIDER_HEIGHT = 16;
constexpr int SLIDERS_SPACING = 2;
constexpr int ROW_SPACING = 6;
constexpr int HUE_MAX = 359;
constexpr int CHANNEL_MAX = 255;

QString groove_style(const QString& stops) {
    return QString("QSlider::groove:horizontal {"
                   " height: 6px; border: 1px solid #2E1608; border-radius: 3px;"
                   " background: qlineargradient(x1:0, y1:0, x2:1, y2:0, %1); }")
            .arg(stops);
}

QString two_stops(const QColor& from, const QColor& to) {
    return QString("stop:0 %1, stop:1 %2").arg(from.name(), to.name());
}

const char* const HUE_STOPS =
        "stop:0 #ff0000, stop:0.17 #ffff00, stop:0.33 #00ff00, stop:0.5 #00ffff, "
        "stop:0.67 #0000ff, stop:0.83 #ff00ff, stop:1 #ff0000";
}  // namespace

ColorSelector::ColorSelector(const QString& title, const QColor& initial, QWidget* parent):
        QWidget(parent),
        hue(new QSlider(Qt::Horizontal, this)),
        saturation(new QSlider(Qt::Horizontal, this)),
        brightness(new QSlider(Qt::Horizontal, this)) {
    const QColor start = initial.toHsv();

    hue->setRange(0, HUE_MAX);
    hue->setValue(std::max(start.hue(), 0));
    saturation->setRange(0, CHANNEL_MAX);
    saturation->setValue(start.saturation());
    brightness->setRange(0, CHANNEL_MAX);
    brightness->setValue(start.value());

    auto* title_label = new QLabel(title, this);
    title_label->setObjectName("selectorLabel");
    title_label->setFixedWidth(COLOR_TITLE_WIDTH);

    auto* sliders = new QVBoxLayout();
    sliders->setSpacing(SLIDERS_SPACING);
    for (QSlider* slider: {hue, saturation, brightness}) {
        slider->setFixedSize(SLIDER_WIDTH, SLIDER_HEIGHT);
        sliders->addWidget(slider);
    }

    auto* row = new QHBoxLayout(this);
    row->setContentsMargins(0, 0, 0, 0);
    row->setSpacing(ROW_SPACING);
    row->addWidget(title_label);
    row->addLayout(sliders);

    hue->setStyleSheet(groove_style(HUE_STOPS));

    const auto on_change = [this]() {
        refresh_grooves();
        emit color_changed(color());
    };

    connect(hue, &QSlider::valueChanged, this, on_change);
    connect(saturation, &QSlider::valueChanged, this, on_change);
    connect(brightness, &QSlider::valueChanged, this, on_change);

    refresh_grooves();
}

QColor ColorSelector::color() const {
    return QColor::fromHsv(hue->value(), saturation->value(), brightness->value());
}

void ColorSelector::refresh_grooves() {
    const int h = hue->value();
    const int s = saturation->value();
    const int v = brightness->value();

    saturation->setStyleSheet(
            groove_style(two_stops(QColor::fromHsv(h, 0, v), QColor::fromHsv(h, CHANNEL_MAX, v))));
    brightness->setStyleSheet(
            groove_style(two_stops(QColor::fromHsv(h, s, 0), QColor::fromHsv(h, s, CHANNEL_MAX))));
}
