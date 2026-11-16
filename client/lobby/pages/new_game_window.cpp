#include "lobby/pages/new_game_window.h"

#include <QGridLayout>
#include <QHBoxLayout>
#include <QLabel>
#include <QLineEdit>
#include <QListWidget>
#include <QVBoxLayout>

#include "lobby/widgets/image_button.h"

namespace {
constexpr int NAME_MAX_LENGTH = 32;
constexpr int NAME_INPUT_WIDTH = 264;
constexpr int NAME_INPUT_HEIGHT = 52;
constexpr int LABEL_GAP = 4;
constexpr int SECTION_SPACING = 16;
constexpr int MAP_LIST_WIDTH = 420;
constexpr int MAP_LIST_HEIGHT = 240;
constexpr int BACK_BUTTON_WIDTH = 92;
constexpr int BACK_BUTTON_HEIGHT = 48;
constexpr int CONTINUE_BUTTON_WIDTH = 164;
constexpr int CONTINUE_BUTTON_HEIGHT = 56;
}  // namespace

NewGameWindow::NewGameWindow(QWidget* parent):
        LobbyWindow(parent),
        name_input(new QLineEdit(this)),
        map_list(new QListWidget(this)),
        continue_button(new ImageButton(":/forward_button.png", "CONTINUAR", this)) {
    QVBoxLayout* inner = build_panel(false);

    auto* back_button = new ImageButton(":/back_button.png", "ATRÁS", this);
    back_button->setFixedSize(BACK_BUTTON_WIDTH, BACK_BUTTON_HEIGHT);
    connect(back_button, &QAbstractButton::clicked, this, &NewGameWindow::back_requested);

    auto* header = new QGridLayout();
    header->setColumnStretch(0, 1);
    header->setColumnStretch(2, 1);
    header->addWidget(back_button, 0, 0, Qt::AlignLeft);
    header->addWidget(create_title("NUEVA PARTIDA"), 0, 1, Qt::AlignCenter);
    inner->addLayout(header);

    auto* name_label = new QLabel("Nombre de la partida", this);
    name_label->setAlignment(Qt::AlignCenter);
    name_input->setFixedSize(NAME_INPUT_WIDTH, NAME_INPUT_HEIGHT);
    name_input->setMaxLength(NAME_MAX_LENGTH);
    name_input->setPlaceholderText("Mi granja");
    name_input->setAlignment(Qt::AlignCenter);

    inner->addSpacing(SECTION_SPACING);
    inner->addWidget(name_label, 0, Qt::AlignHCenter);
    inner->addSpacing(LABEL_GAP);
    inner->addWidget(name_input, 0, Qt::AlignHCenter);

    auto* map_label = new QLabel("Mapa", this);
    map_label->setAlignment(Qt::AlignCenter);
    map_list->setObjectName("gameList");
    map_list->setFixedSize(MAP_LIST_WIDTH, MAP_LIST_HEIGHT);
    map_list->setSelectionMode(QAbstractItemView::SingleSelection);
    map_list->setHorizontalScrollBarPolicy(Qt::ScrollBarAlwaysOff);

    inner->addSpacing(SECTION_SPACING);
    inner->addWidget(map_label, 0, Qt::AlignHCenter);
    inner->addSpacing(LABEL_GAP);
    inner->addWidget(map_list, 0, Qt::AlignHCenter);
    inner->addStretch();

    continue_button->setFixedSize(CONTINUE_BUTTON_WIDTH, CONTINUE_BUTTON_HEIGHT);
    auto* footer = new QHBoxLayout();
    footer->addStretch();
    footer->addWidget(continue_button);
    inner->addLayout(footer);

    connect(name_input, &QLineEdit::textChanged, this, &NewGameWindow::update_continue_enabled);
    connect(name_input, &QLineEdit::returnPressed, this, &NewGameWindow::submit);
    connect(map_list, &QListWidget::itemSelectionChanged, this,
            &NewGameWindow::update_continue_enabled);
    connect(continue_button, &QAbstractButton::clicked, this, &NewGameWindow::submit);

    update_continue_enabled();
}

void NewGameWindow::set_maps(const std::vector<MapInfo>& maps) {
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

void NewGameWindow::reset() { name_input->clear(); }

void NewGameWindow::update_continue_enabled() {
    const bool has_name = !name_input->text().trimmed().isEmpty();
    const bool has_map = !map_list->selectedItems().isEmpty();
    continue_button->setEnabled(has_name && has_map);
}

void NewGameWindow::submit() {
    if (!continue_button->isEnabled()) {
        return;
    }
    const QListWidgetItem* item = map_list->selectedItems().first();
    emit new_game_confirmed(name_input->text().trimmed(),
                            static_cast<MapID>(item->data(Qt::UserRole).toUInt()));
}
