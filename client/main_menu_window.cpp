#include "main_menu_window.h"

#include <QPushButton>
#include <QVBoxLayout>

MainMenuWindow::MainMenuWindow(QWidget* parent): QWidget(parent) {
    setWindowTitle("Menú principal");

    QVBoxLayout* layout = new QVBoxLayout(this);
    // cppcheck-suppress constVariablePointer
    QPushButton* new_game_button = new QPushButton("Nueva partida", this);
    // cppcheck-suppress constVariablePointer
    QPushButton* load_game_button = new QPushButton("Cargar partida", this);
    // cppcheck-suppress constVariablePointer
    QPushButton* join_game_button = new QPushButton("Unirse con código", this);
    layout->addWidget(new_game_button);
    layout->addWidget(load_game_button);
    layout->addWidget(join_game_button);

    connect(new_game_button, &QPushButton::clicked, this, &MainMenuWindow::new_game_requested);
    connect(load_game_button, &QPushButton::clicked, this, &MainMenuWindow::load_game_requested);
    connect(join_game_button, &QPushButton::clicked, this, &MainMenuWindow::join_game_requested);
}
