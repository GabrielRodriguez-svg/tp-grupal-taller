#include "main_menu_window.h"

#include <QVBoxLayout>

#include "image_button.h"

namespace {
constexpr int PANEL_WIDTH = 560;
constexpr int PANEL_HEIGHT = 540;
constexpr int BUTTON_WIDTH = 240;
constexpr int BUTTON_HEIGHT = 48;
constexpr int BUTTON_SPACING = 8;
constexpr int LOGO_BUTTONS_SPACING = 24;
}  // namespace

MainMenuWindow::MainMenuWindow(QWidget* parent): LobbyWindow(parent) {
    setWindowTitle("Menú principal");

    QVBoxLayout* inner = build_panel(PANEL_WIDTH, PANEL_HEIGHT);
    QWidget* panel = inner->parentWidget();

    ImageButton* new_game_button = new ImageButton(":/button.png", "NUEVA PARTIDA", panel);
    ImageButton* load_game_button = new ImageButton(":/button.png", "CARGAR PARTIDA", panel);
    ImageButton* list_games_button = new ImageButton(":/button.png", "LISTAR PARTIDAS", panel);
    ImageButton* exit_button = new ImageButton(":/button.png", "SALIR", panel);

    inner->addSpacing(LOGO_BUTTONS_SPACING);
    inner->addStretch();
    inner->setSpacing(BUTTON_SPACING);
    for (ImageButton* button: {new_game_button, load_game_button, list_games_button, exit_button}) {
        button->setFixedSize(BUTTON_WIDTH, BUTTON_HEIGHT);
        inner->addWidget(button, 0, Qt::AlignHCenter);
    }

    connect(new_game_button, &ImageButton::clicked, this, &MainMenuWindow::new_game_requested);
    connect(load_game_button, &ImageButton::clicked, this, &MainMenuWindow::load_game_requested);
    connect(list_games_button, &ImageButton::clicked, this, &MainMenuWindow::list_games_requested);
    connect(exit_button, &ImageButton::clicked, this, [this]() { window()->close(); });
}
