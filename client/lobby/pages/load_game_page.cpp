#include "lobby/pages/load_game_page.h"

#include <QListWidget>
#include <QString>
#include <QVBoxLayout>

#include "lobby/widgets/image_button.h"

namespace {
constexpr int BUTTON_WIDTH = 200;
constexpr int BUTTON_HEIGHT = 52;
}  // namespace

LoadGamePage::LoadGamePage(QWidget* parent):
        LobbyPage(parent),
        list(new QListWidget(this)),
        load_button(new ImageButton(":/button.png", "CARGAR", this)) {
    QVBoxLayout* inner = build_panel(false);
    build_header(inner, "CARGAR PARTIDA");

    load_button->setFixedSize(BUTTON_WIDTH, BUTTON_HEIGHT);
    load_button->setEnabled(false);

    inner->addWidget(list, 1);
    inner->addWidget(load_button, 0, Qt::AlignHCenter);

    connect(list, &QListWidget::itemSelectionChanged, this,
            [this]() { load_button->setEnabled(list->currentItem() != nullptr); });
    connect(load_button, &ImageButton::clicked, this, [this]() {
        const QListWidgetItem* item = list->currentItem();
        if (item != nullptr) {
            emit load_requested(item->data(Qt::UserRole).toUInt());
        }
    });
}

void LoadGamePage::set_games(const std::vector<GameInfo>& games) {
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
