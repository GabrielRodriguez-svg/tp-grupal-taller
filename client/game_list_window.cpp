#include "game_list_window.h"

#include <QHBoxLayout>
#include <QLabel>
#include <QLineEdit>
#include <QListWidget>
#include <QVBoxLayout>

#include "image_button.h"

namespace {
constexpr int PANEL_WIDTH = 700;
constexpr int PANEL_HEIGHT = 540;
constexpr int CODE_INPUT_WIDTH = 150;
constexpr int CODE_INPUT_HEIGHT = 52;
constexpr int JOIN_ROW_SPACING = 8;
constexpr int REFRESH_BUTTON_SIZE = 38;
constexpr int JOIN_BUTTON_SIZE = 52;
}  // namespace

GameListWindow::GameListWindow(QWidget* parent):
        LobbyWindow(parent),
        list(new QListWidget(this)),
        join_row(new QListWidget(this)),
        code_input(new QLineEdit(join_row)),
        join_button(new ImageButton(":/right_arrow_button.png", "", join_row)),
        refresh_button(new ImageButton(":/refresh_button.png", "", join_row)) {
    QVBoxLayout* inner = build_panel(PANEL_WIDTH, PANEL_HEIGHT, false);
    add_back_button();

    QLabel* title = new QLabel("PARTIDAS MULTIJUGADOR", inner->parentWidget());
    title->setAlignment(Qt::AlignCenter);
    // cppcheck-suppress constVariablePointer
    QLabel* code_label = new QLabel("CODIGO:", join_row);

    join_row->setObjectName("joinRow");
    join_row->setFixedHeight(CODE_INPUT_HEIGHT);

    refresh_button->setFixedSize(REFRESH_BUTTON_SIZE, REFRESH_BUTTON_SIZE);
    refresh_button->setToolTip("ACTUALIZAR");
    code_input->setFixedSize(CODE_INPUT_WIDTH, CODE_INPUT_HEIGHT);
    join_button->setFixedSize(JOIN_BUTTON_SIZE, JOIN_BUTTON_SIZE);
    join_button->setToolTip("UNIRSE");

    QHBoxLayout* header = new QHBoxLayout();
    header->addWidget(refresh_button);
    header->addWidget(title, 1);
    header->addSpacing(REFRESH_BUTTON_SIZE);

    QHBoxLayout* row = new QHBoxLayout(join_row);
    row->setContentsMargins(0, 0, 0, 0);
    row->setSpacing(JOIN_ROW_SPACING);
    row->addStretch();
    row->addWidget(code_label);
    row->addWidget(code_input);
    row->addWidget(join_button);
    row->addStretch();

    inner->addLayout(header);
    inner->addWidget(list, 1);
    inner->addWidget(join_row);

    list->setSelectionMode(QAbstractItemView::SingleSelection);
    join_row->setEnabled(false);

    connect(list, &QListWidget::itemSelectionChanged, this, [this]() {
        code_input->clear();
        update_join_row();
    });
    connect(join_button, &ImageButton::clicked, this, &GameListWindow::submit_code);
    connect(code_input, &QLineEdit::returnPressed, this, &GameListWindow::submit_code);
    connect(refresh_button, &ImageButton::clicked, this, &GameListWindow::refresh_requested);
}

void GameListWindow::set_games(const std::vector<GameInfo>& games) {
    list->clear();

    if (games.empty()) {
        QListWidgetItem* empty = new QListWidgetItem("No hay partidas disponibles", list);
        empty->setFlags(Qt::NoItemFlags);
        return;
    }

    for (const GameInfo& game: games) {
        const QString text = QString("%1   -   %2/%3 jugadores   -   %4")
                                     .arg(QString::fromStdString(game.name))
                                     .arg(static_cast<int>(game.players))
                                     .arg(static_cast<int>(game.max_players));
        QListWidgetItem* item = new QListWidgetItem(text, list);
        item->setData(Qt::UserRole, game.id);
    }

    update_join_row();
}

void GameListWindow::set_busy(bool busy) {
    list->setEnabled(!busy);
    refresh_button->setEnabled(!busy);
    update_join_row();
}

void GameListWindow::submit_code() {
    const QListWidgetItem* item = list->currentItem();
    const QString code = code_input->text().trimmed();
    if (item == nullptr || code.isEmpty()) {
        return;
    }
    emit join_requested(item->data(Qt::UserRole).toUInt(), code);
}

void GameListWindow::update_join_row() {
    join_row->setEnabled(list->isEnabled() && list->currentItem() != nullptr);
}
