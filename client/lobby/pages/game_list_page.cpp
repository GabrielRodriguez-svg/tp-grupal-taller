#include "lobby/pages/game_list_page.h"

#include <QHBoxLayout>
#include <QLabel>
#include <QLineEdit>
#include <QListWidget>
#include <QVBoxLayout>

#include "lobby/widgets/image_button.h"

namespace {
constexpr int JOIN_BUTTON_WIDTH = 80;
constexpr int JOIN_BUTTON_HEIGHT = 52;
constexpr int REFRESH_SIZE = 44;
constexpr int CODE_INPUT_WIDTH = 200;
constexpr int CODE_INPUT_HEIGHT = 52;
constexpr int JOIN_ROW_SPACING = 4;
constexpr int SIDE_COLUMNS_STRETCH = 1;
}  // namespace

GameListPage::GameListPage(QWidget* parent):
        LobbyPage(parent),
        list(new QListWidget(this)),
        code_input(new QLineEdit(this)),
        join_button(new ImageButton(":/forward_button.png", "OK", this)),
        refresh_button(new ImageButton(":/refresh_button.png", "", this)) {
    QVBoxLayout* inner = build_panel(false);
    QWidget* panel = inner->parentWidget();
    build_header(inner, "PARTIDAS MULTIJUGADOR", refresh_button);

    refresh_button->setFixedSize(REFRESH_SIZE, REFRESH_SIZE);
    code_input->setFixedSize(CODE_INPUT_WIDTH, CODE_INPUT_HEIGHT);
    join_button->setFixedSize(JOIN_BUTTON_WIDTH, JOIN_BUTTON_HEIGHT);

    QHBoxLayout* join_row = new QHBoxLayout();
    join_row->setSpacing(JOIN_ROW_SPACING);
    join_row->addStretch();
    join_row->addWidget(new QLabel("CÓDIGO:", panel));
    join_row->addWidget(code_input);
    join_row->addWidget(join_button);
    join_row->addStretch();

    inner->addWidget(list, 1);
    inner->addLayout(join_row);

    connect(join_button, &ImageButton::clicked, this, &GameListPage::submit_code);
    connect(code_input, &QLineEdit::returnPressed, this, &GameListPage::submit_code);
    connect(refresh_button, &ImageButton::clicked, this, &GameListPage::refresh_requested);
}

void GameListPage::set_games(const std::vector<GameEntry>& games) {
    list->clear();

    if (games.empty()) {
        QListWidgetItem* empty = new QListWidgetItem("No hay partidas disponibles", list);
        empty->setFlags(Qt::NoItemFlags);
        return;
    }

    for (const GameEntry& game: games) {
        const QString text = QString("%1   -   %2/%3 jugadores")
                                     .arg(QString::fromStdString(game.name))
                                     .arg(static_cast<int>(game.players))
                                     .arg(static_cast<int>(game.max_players));
        new QListWidgetItem(text, list);
    }
}

void GameListPage::set_busy(bool busy) {
    list->setEnabled(!busy);
    code_input->setEnabled(!busy);
    join_button->setEnabled(!busy);
    refresh_button->setEnabled(!busy);
}

void GameListPage::submit_code() {
    const QString code = code_input->text().trimmed();
    if (!code.isEmpty()) {
        emit code_submitted(code);
    }
}
