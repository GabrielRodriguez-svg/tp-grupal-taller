#include "lobby/pages/game_list_window.h"

#include <QGridLayout>
#include <QHBoxLayout>
#include <QLabel>
#include <QLineEdit>
#include <QListWidget>
#include <QVBoxLayout>

#include "lobby/widgets/image_button.h"

namespace {
constexpr int BACK_BUTTON_WIDTH = 92;
constexpr int BACK_BUTTON_HEIGHT = 48;
constexpr int JOIN_BUTTON_WIDTH = 80;
constexpr int JOIN_BUTTON_HEIGHT = 52;
constexpr int ICON_SIZE = 44;
constexpr int CODE_INPUT_WIDTH = 200;
constexpr int CODE_INPUT_HEIGHT = 52;
constexpr int JOIN_ROW_SPACING = 4;
constexpr int SIDE_COLUMNS_STRETCH = 1;
}  // namespace

GameListWindow::GameListWindow(QWidget* parent):
        LobbyWindow(parent),
        list(new QListWidget(this)),
        code_input(new QLineEdit(this)),
        join_button(new ImageButton(":/forward_button.png", "OK", this)),
        refresh_button(new ImageButton(":/refresh_button.png", "", this)) {
    QVBoxLayout* inner = build_panel(false);
    QWidget* panel = inner->parentWidget();

    ImageButton* back_button = new ImageButton(":/back_button.png", "ATRÁS", panel);
    QLabel* title = create_title("PARTIDAS MULTIJUGADOR");
    title->setAlignment(Qt::AlignCenter);
    // cppcheck-suppress constVariablePointer
    QLabel* code_label = new QLabel("CÓDIGO:", panel);

    list->setObjectName("gameList");
    list->setSelectionMode(QAbstractItemView::NoSelection);

    back_button->setFixedSize(BACK_BUTTON_WIDTH, BACK_BUTTON_HEIGHT);
    refresh_button->setFixedSize(ICON_SIZE, ICON_SIZE);
    refresh_button->setToolTip("ACTUALIZAR");
    code_input->setFixedSize(CODE_INPUT_WIDTH, CODE_INPUT_HEIGHT);
    join_button->setFixedSize(JOIN_BUTTON_WIDTH, JOIN_BUTTON_HEIGHT);
    join_button->setToolTip("UNIRSE");

    QGridLayout* header = new QGridLayout();
    header->setColumnStretch(0, SIDE_COLUMNS_STRETCH);
    header->setColumnStretch(2, SIDE_COLUMNS_STRETCH);
    header->addWidget(back_button, 0, 0, Qt::AlignLeft | Qt::AlignVCenter);
    header->addWidget(title, 0, 1, Qt::AlignCenter);
    header->addWidget(refresh_button, 0, 2, Qt::AlignRight | Qt::AlignVCenter);

    QHBoxLayout* join_row = new QHBoxLayout();
    join_row->setSpacing(JOIN_ROW_SPACING);
    join_row->addStretch();
    join_row->addWidget(code_label);
    join_row->addWidget(code_input);
    join_row->addWidget(join_button);
    join_row->addStretch();

    inner->addLayout(header);
    inner->addWidget(list, 1);
    inner->addLayout(join_row);

    connect(back_button, &ImageButton::clicked, this, &LobbyWindow::back_requested);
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
}

void GameListWindow::set_busy(bool busy) {
    list->setEnabled(!busy);
    code_input->setEnabled(!busy);
    join_button->setEnabled(!busy);
    refresh_button->setEnabled(!busy);
}

void GameListWindow::submit_code() {
    const QString code = code_input->text().trimmed();
    if (!code.isEmpty()) {
        emit code_submitted(code);
    }
}
