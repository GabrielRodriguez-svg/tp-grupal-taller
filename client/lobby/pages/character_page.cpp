#include "lobby/pages/character_page.h"

#include <QHBoxLayout>
#include <QLineEdit>
#include <QVBoxLayout>
#include <cstdint>

#include "lobby/widgets/character_preview.h"
#include "lobby/widgets/color_selector.h"
#include "lobby/widgets/image_button.h"
#include "lobby/widgets/option_selector.h"

namespace {
constexpr int OPTIONS = CharacterPreview::OPTIONS_COUNT;
constexpr int NAME_MAX_LENGTH = 16;
constexpr int NAME_INPUT_WIDTH = 264;
constexpr int NAME_INPUT_HEIGHT = 52;
constexpr int SECTION_SPACING = 16;
constexpr int SELECTORS_SPACING = 6;
constexpr int PREVIEW_WIDTH = 220;
constexpr int PREVIEW_HEIGHT = 300;
constexpr int OK_BUTTON_WIDTH = 164;
constexpr int OK_BUTTON_HEIGHT = 56;

const QColor DEFAULT_HAIR_COLOR(122, 74, 33);
const QColor DEFAULT_PANTS_COLOR(70, 90, 150);
}  // namespace

CharacterPage::CharacterPage(QWidget* parent):
        LobbyPage(parent),
        name_input(new QLineEdit(this)),
        hair(new OptionSelector("Pelo", OPTIONS, true, this)),
        accessory(new OptionSelector("Accesorio", OPTIONS, true, this)),
        hat(new OptionSelector("Sombrero", OPTIONS, true, this)),
        pants(new OptionSelector("Pantalón", OPTIONS, false, this)),
        shirt(new OptionSelector("Remera", OPTIONS, false, this)),
        hair_color(new ColorSelector("Color de pelo", DEFAULT_HAIR_COLOR, this)),
        pants_color(new ColorSelector("Color de pantalón", DEFAULT_PANTS_COLOR, this)),
        preview(new CharacterPreview(this)) {
    QVBoxLayout* inner = build_panel(false);
    build_header(inner, "TU PERSONAJE");

    name_input->setFixedSize(NAME_INPUT_WIDTH, NAME_INPUT_HEIGHT);
    name_input->setMaxLength(NAME_MAX_LENGTH);
    name_input->setAlignment(Qt::AlignCenter);
    inner->addSpacing(SECTION_SPACING);
    add_field(inner, "Nombre", name_input);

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
    add_footer_button(inner, ok_button);
    connect(ok_button, &QAbstractButton::clicked, this, &CharacterPage::confirm);

    for (const OptionSelector* selector: {hair, accessory, hat, pants, shirt}) {
        connect(selector, &OptionSelector::value_changed, this, &CharacterPage::update_preview);
    }
    connect(hair_color, &ColorSelector::color_changed, this, &CharacterPage::update_preview);
    connect(pants_color, &ColorSelector::color_changed, this, &CharacterPage::update_preview);
    connect(name_input, &QLineEdit::returnPressed, this, &CharacterPage::confirm);

    update_preview();
}

void CharacterPage::confirm() {
    // TODO(server): enviar hair_color->color() y pants_color->color() cuando el
    // protocolo incluya el color en Appearance
    const QString name = name_input->text().trimmed();
    if (name.isEmpty()) {
        name_input->setFocus();
        return;
    }
    emit character_confirmed(name, current_appearance());
}

Appearance CharacterPage::current_appearance() const {
    return Appearance{static_cast<uint8_t>(hair->value()), static_cast<uint8_t>(accessory->value()),
                      static_cast<uint8_t>(hat->value()), static_cast<uint8_t>(pants->value()),
                      static_cast<uint8_t>(shirt->value())};
}

void CharacterPage::update_preview() {
    preview->set_appearance(current_appearance(), hair_color->color(), pants_color->color());
}
