#include "lobby/pages/settings_page.h"

#include <QHBoxLayout>
#include <QLabel>
#include <QSlider>
#include <QVBoxLayout>

namespace {
constexpr int MAX_VOLUME = 100;
constexpr int ROW_WIDTH = 420;
constexpr int ROW_HEIGHT = 40;
constexpr int VALUE_LABEL_WIDTH = 80;
constexpr int SECTION_SPACING = 24;
}  // namespace

SettingsPage::SettingsPage(QWidget* parent):
        LobbyPage(parent),
        music_slider(new QSlider(Qt::Horizontal, this)),
        effects_slider(new QSlider(Qt::Horizontal, this)) {
    QVBoxLayout* inner = build_panel(false);
    build_header(inner, "CONFIGURACIÓN");

    inner->addSpacing(SECTION_SPACING * 2);
    add_field(inner, "Música", build_volume_row(music_slider));
    inner->addSpacing(SECTION_SPACING);
    add_field(inner, "Efectos", build_volume_row(effects_slider));
    inner->addStretch();

    connect(music_slider, &QSlider::valueChanged, this, &SettingsPage::music_volume_changed);
    connect(effects_slider, &QSlider::valueChanged, this, &SettingsPage::effects_volume_changed);
    connect(effects_slider, &QSlider::sliderReleased, this, &SettingsPage::effects_volume_released);
}

QWidget* SettingsPage::build_volume_row(QSlider* slider) {
    slider->setObjectName("volumeSlider");
    slider->setRange(0, MAX_VOLUME);

    QLabel* value = new QLabel("0%", this);
    value->setFixedWidth(VALUE_LABEL_WIDTH);
    value->setAlignment(Qt::AlignCenter);
    connect(slider, &QSlider::valueChanged, value,
            [value](int percent) { value->setText(QString::number(percent) + "%"); });

    QWidget* row = new QWidget(this);
    row->setFixedSize(ROW_WIDTH, ROW_HEIGHT);
    QHBoxLayout* layout = new QHBoxLayout(row);
    layout->setContentsMargins(0, 0, 0, 0);
    layout->addWidget(slider);
    layout->addWidget(value);
    return row;
}

void SettingsPage::set_volumes(int music_percent, int effects_percent) {
    music_slider->setValue(music_percent);
    effects_slider->setValue(effects_percent);
}
