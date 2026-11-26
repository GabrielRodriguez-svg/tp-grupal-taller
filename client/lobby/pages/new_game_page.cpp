#include "lobby/pages/new_game_page.h"

#include <QHBoxLayout>
#include <QLineEdit>
#include <QListWidget>
#include <QVBoxLayout>

#include "lobby/widgets/image_button.h"

namespace {
constexpr int NAME_MAX_LENGTH = 32;
constexpr int NAME_INPUT_WIDTH = 264;
constexpr int NAME_INPUT_HEIGHT = 52;
constexpr int SECTION_SPACING = 16;
constexpr int MAP_LIST_WIDTH = 420;
constexpr int MAP_LIST_HEIGHT = 135;
constexpr int CONTINUE_BUTTON_WIDTH = 164;
constexpr int CONTINUE_BUTTON_HEIGHT = 56;
}  // namespace

NewGamePage::NewGamePage(QWidget* parent):
        LobbyPage(parent),
        name_input(new QLineEdit(this)),
        map_list(new QListWidget(this)),
        continue_button(new ImageButton(":/forward_button.png", "CONTINUAR", this)) {
    QVBoxLayout* inner = build_panel(false);
    build_header(inner, "NUEVA PARTIDA");

    name_input->setFixedSize(NAME_INPUT_WIDTH, NAME_INPUT_HEIGHT);
    name_input->setMaxLength(NAME_MAX_LENGTH);
    name_input->setAlignment(Qt::AlignCenter);
    inner->addSpacing(SECTION_SPACING);
    add_field(inner, "Nombre", name_input);

    map_list->setFixedSize(MAP_LIST_WIDTH, MAP_LIST_HEIGHT);
    map_list->setSelectionMode(QAbstractItemView::SingleSelection);
    map_list->setHorizontalScrollBarPolicy(Qt::ScrollBarAlwaysOff);
    inner->addSpacing(SECTION_SPACING);
    add_field(inner, "Mapa", map_list);

    inner->addStretch();

    add_footer_button(inner, continue_button);

    connect(name_input, &QLineEdit::textChanged, this, &NewGamePage::update_continue_enabled);
    connect(name_input, &QLineEdit::returnPressed, this, &NewGamePage::submit);
    connect(map_list, &QListWidget::itemSelectionChanged, this,
            &NewGamePage::update_continue_enabled);
    connect(continue_button, &QAbstractButton::clicked, this, &NewGamePage::submit);

    update_continue_enabled();
}

void NewGamePage::set_maps(const std::vector<MapInfo>& maps) {
    map_list->clear();

    if (maps.empty()) {
        auto* item = new QListWidgetItem("No hay mapas disponibles", map_list);
        item->setFlags(Qt::NoItemFlags);
        item->setTextAlignment(Qt::AlignCenter);
        update_continue_enabled();
        return;
    }

    for (const MapInfo& map: maps) {
        auto* item = new QListWidgetItem(QString::fromStdString(map.name), map_list);
        item->setData(Qt::UserRole, static_cast<unsigned int>(map.id));
        item->setTextAlignment(Qt::AlignCenter);
    }
    map_list->setCurrentRow(0);
    update_continue_enabled();
}

void NewGamePage::reset() { name_input->clear(); }

void NewGamePage::update_continue_enabled() {
    const bool has_name = !name_input->text().trimmed().isEmpty();
    const bool has_map = !map_list->selectedItems().isEmpty();
    continue_button->setEnabled(has_name && has_map);
}

void NewGamePage::submit() {
    if (!continue_button->isEnabled() || map_list->selectedItems().isEmpty()) {
        return;
    }
    const QListWidgetItem* item = map_list->selectedItems().first();
    emit new_game_confirmed(name_input->text().trimmed(),
                            static_cast<MapID>(item->data(Qt::UserRole).toUInt()));
}
