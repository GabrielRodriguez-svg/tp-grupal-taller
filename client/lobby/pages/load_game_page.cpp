#include "lobby/pages/load_game_page.h"

#include <QIcon>
#include <QListWidget>
#include <QString>
#include <QVBoxLayout>
#include <algorithm>

#include "lobby/widgets/character_renderer.h"
#include "lobby/widgets/image_button.h"

namespace {
constexpr int ICON_SCALE = 2;
constexpr int BUTTON_WIDTH = 200;
constexpr int BUTTON_HEIGHT = 52;
}  // namespace

LoadGamePage::LoadGamePage(const CharacterRenderer& renderer, QWidget* parent):
        LobbyPage(parent),
        renderer(renderer),
        list(new QListWidget(this)),
        load_button(new ImageButton(":/button.png", "CARGAR", this)) {
    QVBoxLayout* inner = build_panel(false);
    build_header(inner, "CARGAR PARTIDA");

    list->setIconSize(
            QSize(CharacterRenderer::WIDTH * ICON_SCALE, CharacterRenderer::HEIGHT * ICON_SCALE));
    load_button->setFixedSize(BUTTON_WIDTH, BUTTON_HEIGHT);
    load_button->setEnabled(false);

    inner->addWidget(list, 1);
    inner->addWidget(load_button, 0, Qt::AlignHCenter);

    connect(list, &QListWidget::itemSelectionChanged, this,
            [this]() { load_button->setEnabled(list->currentItem() != nullptr); });
    connect(load_button, &ImageButton::clicked, this, [this]() {
        const QListWidgetItem* item = list->currentItem();
        if (item != nullptr) {
            emit load_requested(static_cast<GameID>(item->data(Qt::UserRole).toUInt()));
        }
    });
}

void LoadGamePage::set_games(const std::vector<SavedGame>& saved,
                             const std::vector<GameEntry>& infos) {
    list->clear();

    for (const SavedGame& save: saved) {
        const auto info = std::find_if(infos.begin(), infos.end(), [&save](const GameEntry& game) {
            return game.id == save.game_id;
        });
        if (info == infos.end()) {
            continue;
        }

        const QString text =
                QString("Nombre de la partida: %1\nNombre del personaje: %2\nMultijugador: %3")
                        .arg(QString::fromStdString(info->name),
                             QString::fromStdString(save.character_name),
                             QString(info->multiplayer ? "Sí" : "No"));
        auto* item = new QListWidgetItem(text, list);
        item->setIcon(QIcon(
                renderer.render(save.appearance)
                        .scaled(list->iconSize(), Qt::IgnoreAspectRatio, Qt::FastTransformation)));
        item->setData(Qt::UserRole, save.game_id);
    }

    if (list->count() == 0) {
        auto* empty = new QListWidgetItem("No tenes partidas guardadas", list);
        empty->setFlags(Qt::NoItemFlags);
    }

    load_button->setEnabled(list->currentItem() != nullptr);
}
