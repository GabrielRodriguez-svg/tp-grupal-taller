#include "lobby/pages/load_game_window.h"

#include <QGridLayout>
#include <QLabel>
#include <QListWidget>
#include <QString>
#include <QVBoxLayout>

#include "lobby/widgets/image_button.h"

namespace {
constexpr int BACK_BUTTON_WIDTH = 92;
constexpr int BACK_BUTTON_HEIGHT = 48;
constexpr int ICON_SIZE = 48;
constexpr int BUTTON_WIDTH = 200;
constexpr int BUTTON_HEIGHT = 52;
constexpr int SIDE_COLUMNS_STRETCH = 1;
}  // namespace

LoadGameWindow::LoadGameWindow(QWidget* parent):
        LobbyWindow(parent),
        list(new QListWidget(this)),
        load_button(new ImageButton(":/button.png", "JUGAR", this)) {
    QVBoxLayout* inner = build_panel(false);
    QWidget* panel = inner->parentWidget();

    ImageButton* back_button = new ImageButton(":/back_button.png", "ATRÁS", panel);
    QLabel* title = create_title("CARGAR PARTIDA");
    title->setAlignment(Qt::AlignCenter);

    back_button->setFixedSize(BACK_BUTTON_WIDTH, BACK_BUTTON_HEIGHT);
    load_button->setFixedSize(BUTTON_WIDTH, BUTTON_HEIGHT);
    load_button->setEnabled(false);

    QGridLayout* header = new QGridLayout();
    header->setColumnStretch(0, SIDE_COLUMNS_STRETCH);
    header->setColumnStretch(2, SIDE_COLUMNS_STRETCH);
    header->addWidget(back_button, 0, 0, Qt::AlignLeft | Qt::AlignVCenter);
    header->addWidget(title, 0, 1, Qt::AlignCenter);

    inner->addLayout(header);
    inner->addWidget(list, 1);
    inner->addWidget(load_button, 0, Qt::AlignHCenter);

    connect(back_button, &ImageButton::clicked, this, &LobbyWindow::back_requested);
    connect(list, &QListWidget::itemSelectionChanged, this,
            [this]() { load_button->setEnabled(list->currentItem() != nullptr); });
    connect(load_button, &ImageButton::clicked, this, [this]() {
        const QListWidgetItem* item = list->currentItem();
        if (item != nullptr) {
            emit load_requested(item->data(Qt::UserRole).toUInt());
        }
    });
}

void LoadGameWindow::set_games(const std::vector<GameInfo>& games) {
    list->clear();

    if (games.empty()) {
        QListWidgetItem* empty = new QListWidgetItem("No tenes partidas guardadas", list);
        empty->setFlags(Qt::NoItemFlags);
    }

    for (const GameInfo& game: games) {
        const QString text = QString("%1   -   %2/%3 jugadores")
                                     .arg(QString::fromStdString(game.name))
                                     .arg(static_cast<int>(game.players))
                                     .arg(static_cast<int>(game.max_players));
        QListWidgetItem* item = new QListWidgetItem(text, list);
        item->setData(Qt::UserRole, game.id);
    }

    load_button->setEnabled(list->currentItem() != nullptr);
}
