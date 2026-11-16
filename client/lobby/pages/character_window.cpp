#include "lobby/pages/character_window.h"

#include <QGridLayout>
#include <QHBoxLayout>
#include <QLabel>
#include <QLineEdit>
#include <QVBoxLayout>
#include <cstdint>

#include "lobby/widgets/character_preview.h"
#include "lobby/widgets/color_selector.h"
#include "lobby/widgets/image_button.h"
#include "lobby/widgets/option_selector.h"

namespace {
// TODO(assets): cantidades reales segun los sprites disponibles
constexpr int HAIR_COUNT = CharacterPreview::OPTIONS_COUNT;
constexpr int ACCESSORY_COUNT = CharacterPreview::OPTIONS_COUNT;
constexpr int HAT_COUNT = CharacterPreview::OPTIONS_COUNT;
constexpr int PANTS_COUNT = CharacterPreview::OPTIONS_COUNT;
constexpr int SHIRT_COUNT = CharacterPreview::OPTIONS_COUNT;

constexpr int NAME_MAX_LENGTH = 16;
constexpr int NAME_INPUT_WIDTH = 264;
constexpr int NAME_INPUT_HEIGHT = 52;
constexpr int NAME_LABEL_GAP = 4;
constexpr int SECTION_SPACING = 16;
constexpr int SELECTORS_SPACING = 6;
constexpr int PREVIEW_WIDTH = 220;
constexpr int PREVIEW_HEIGHT = 300;
constexpr int BACK_BUTTON_WIDTH = 92;
constexpr int BACK_BUTTON_HEIGHT = 48;
constexpr int OK_BUTTON_WIDTH = 164;
constexpr int OK_BUTTON_HEIGHT = 56;

const QColor DEFAULT_HAIR_COLOR(122, 74, 33);
const QColor DEFAULT_PANTS_COLOR(70, 90, 150);
}  // namespace

CharacterWindow::CharacterWindow(QWidget* parent):
        LobbyWindow(parent),
        title(create_title("")),
        name_input(new QLineEdit(this)),
        hair(new OptionSelector("Pelo", HAIR_COUNT, true, this)),
        accessory(new OptionSelector("Accesorio", ACCESSORY_COUNT, true, this)),
        hat(new OptionSelector("Sombrero", HAT_COUNT, true, this)),
        pants(new OptionSelector("Pantalón", PANTS_COUNT, false, this)),
        shirt(new OptionSelector("Remera", SHIRT_COUNT, false, this)),
        hair_color(new ColorSelector("Color de pelo", DEFAULT_HAIR_COLOR, this)),
        pants_color(new ColorSelector("Color de pantalón", DEFAULT_PANTS_COLOR, this)),
        preview(new CharacterPreview(this)) {
    QVBoxLayout* inner = build_panel(false);

    auto* back_button = new ImageButton(":/back_button.png", "ATRÁS", this);
    back_button->setFixedSize(BACK_BUTTON_WIDTH, BACK_BUTTON_HEIGHT);
    connect(back_button, &QAbstractButton::clicked, this, &CharacterWindow::back_requested);

    auto* header = new QGridLayout();
    header->setColumnStretch(0, 1);
    header->setColumnStretch(2, 1);
    header->addWidget(back_button, 0, 0, Qt::AlignLeft);
    header->addWidget(title, 0, 1, Qt::AlignCenter);
    inner->addLayout(header);

    auto* name_label = new QLabel("Nombre del personaje", this);
    name_label->setAlignment(Qt::AlignCenter);

    name_input->setFixedSize(NAME_INPUT_WIDTH, NAME_INPUT_HEIGHT);
    name_input->setMaxLength(NAME_MAX_LENGTH);
    name_input->setAlignment(Qt::AlignCenter);

    inner->addSpacing(SECTION_SPACING);
    inner->addWidget(name_label, 0, Qt::AlignHCenter);
    inner->addSpacing(NAME_LABEL_GAP);
    inner->addWidget(name_input, 0, Qt::AlignHCenter);

    auto* selectors_column = new QVBoxLayout();
    selectors_column->setSpacing(SELECTORS_SPACING);
    selectors_column->addStretch();
    selectors_column->addWidget(hair, 0, Qt::AlignHCenter);
    selectors_column->addWidget(hair_color, 0, Qt::AlignHCenter);
    selectors_column->addWidget(accessory, 0, Qt::AlignHCenter);
    selectors_column->addWidget(hat, 0, Qt::AlignHCenter);
    selectors_column->addWidget(pants, 0, Qt::AlignHCenter);
    selectors_column->addWidget(pants_color, 0, Qt::AlignHCenter);
    selectors_column->addWidget(shirt, 0, Qt::AlignHCenter);
    selectors_column->addStretch();

    preview->setFixedSize(PREVIEW_WIDTH, PREVIEW_HEIGHT);

    auto* preview_column = new QVBoxLayout();
    preview_column->addStretch();
    preview_column->addWidget(preview, 0, Qt::AlignHCenter);
    preview_column->addStretch();

    auto* columns = new QHBoxLayout();
    columns->addLayout(selectors_column, 1);
    columns->addLayout(preview_column, 1);
    inner->addLayout(columns, 1);

    auto* ok_button = new ImageButton(":/forward_button.png", "CONTINUAR", this);
    ok_button->setFixedSize(OK_BUTTON_WIDTH, OK_BUTTON_HEIGHT);
    connect(ok_button, &QAbstractButton::clicked, this, &CharacterWindow::confirm);

    auto* footer = new QHBoxLayout();
    footer->addStretch();
    footer->addWidget(ok_button);
    inner->addLayout(footer);

    for (const OptionSelector* selector: {hair, accessory, hat, pants, shirt}) {
        connect(selector, &OptionSelector::value_changed, this, &CharacterWindow::update_preview);
    }
    connect(hair_color, &ColorSelector::color_changed, this, &CharacterWindow::update_preview);
    connect(pants_color, &ColorSelector::color_changed, this, &CharacterWindow::update_preview);
    update_preview();
}

void CharacterWindow::set_mode(Mode mode) {
    // TODO: en NEW_GAME pedir tambien nombre de la partida y mapa (LIST_MAPS)
    title->setText(mode == NEW_GAME ? "NUEVA PARTIDA" : "UNIRSE A UNA PARTIDA");
}

void CharacterWindow::confirm() {
    // TODO(server): enviar hair_color->color() y pants_color->color() cuando el
    // protocolo incluya el color en Appearance
    const QString name = name_input->text().trimmed();
    if (name.isEmpty()) {
        name_input->setFocus();
        return;
    }
    emit character_confirmed(name, current_appearance());
}

Appearance CharacterWindow::current_appearance() const {
    return Appearance{static_cast<uint8_t>(hair->value()), static_cast<uint8_t>(accessory->value()),
                      static_cast<uint8_t>(hat->value()), static_cast<uint8_t>(pants->value()),
                      static_cast<uint8_t>(shirt->value())};
}

void CharacterWindow::update_preview() {
    preview->set_appearance(current_appearance(), hair_color->color(), pants_color->color());
}
