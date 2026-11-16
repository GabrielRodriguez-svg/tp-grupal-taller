#include "lobby/pages/main_menu_window.h"

#include <QVBoxLayout>

#include "lobby/widgets/image_button.h"

namespace {
constexpr int BUTTON_WIDTH = 240;
constexpr int BUTTON_HEIGHT = 52;
constexpr int BUTTON_SPACING = 8;
constexpr int LOGO_BUTTONS_SPACING = 24;
}  // namespace

MainMenuWindow::MainMenuWindow(QWidget* parent): LobbyWindow(parent) {
    QVBoxLayout* inner = build_panel();
    QWidget* panel = inner->parentWidget();

    ImageButton* new_game_button = new ImageButton(":/button.png", "NUEVA PARTIDA", panel);
    ImageButton* load_game_button = new ImageButton(":/button.png", "CARGAR PARTIDA", panel);
    ImageButton* list_games_button = new ImageButton(":/button.png", "LISTAR PARTIDAS", panel);
    ImageButton* join_with_code_button =
            new ImageButton(":/button.png", "UNIRSE CON CÓDIGO", panel);

    inner->addSpacing(LOGO_BUTTONS_SPACING);
    inner->setSpacing(BUTTON_SPACING);
    for (ImageButton* button:
         {new_game_button, load_game_button, list_games_button, join_with_code_button}) {
        button->setFixedSize(BUTTON_WIDTH, BUTTON_HEIGHT);
        inner->addWidget(button, 0, Qt::AlignHCenter);
    }
    inner->addStretch();

    connect(new_game_button, &ImageButton::clicked, this, &MainMenuWindow::new_game_requested);
    connect(load_game_button, &ImageButton::clicked, this, &MainMenuWindow::load_game_requested);
    connect(list_games_button, &ImageButton::clicked, this, &MainMenuWindow::list_games_requested);
    connect(join_with_code_button, &ImageButton::clicked, this,
            &MainMenuWindow::join_with_code_requested);
}
