#include "lobby.h"

#include <QMessageBox>
#include <string>
#include <utility>
#include <vector>

#include "connect_window.h"
#include "game_list_window.h"
#include "load_game_window.h"
#include "main_menu_window.h"

Lobby::Lobby():
        connection(),
        frame(),
        connect_page(new ConnectWindow()),
        main_menu(new MainMenuWindow()),
        game_list_page(new GameListWindow()),
        load_game_page(new LoadGameWindow()),
        saved_games(),
        connect_task() {
    frame.add_page(connect_page);
    frame.add_page(main_menu);
    frame.add_page(game_list_page);
    frame.add_page(load_game_page);

    connect(connect_page, &ConnectWindow::connect_requested, this, &Lobby::on_connect_requested);
    connect(main_menu, &MainMenuWindow::new_game_requested, this, &Lobby::on_new_game_requested);
    connect(main_menu, &MainMenuWindow::load_game_requested, this, &Lobby::on_load_game_requested);
    connect(main_menu, &MainMenuWindow::list_games_requested, this,
            &Lobby::on_list_games_requested);
    connect(game_list_page, &GameListWindow::refresh_requested, this,
            &Lobby::on_list_games_requested);
    connect(game_list_page, &GameListWindow::join_requested, this, &Lobby::on_join_requested);
    connect(game_list_page, &GameListWindow::back_requested, this,
            &Lobby::on_back_to_menu_requested);
    connect(load_game_page, &LoadGameWindow::load_requested, this, &Lobby::on_load_game_selected);
    connect(load_game_page, &LoadGameWindow::back_requested, this,
            &Lobby::on_back_to_menu_requested);
}

Lobby::~Lobby() {
    if (connect_task) {
        connect_task->join();
    }
}

void Lobby::start() {
    frame.show_page(connect_page);
    frame.showFullScreen();
}

void Lobby::on_connect_requested(const QString& host, const QString& port) {
    if (connect_task) {
        return;
    }
    connect_page->set_busy(true);
    connect_task = std::make_unique<ConnectTask>(host.toStdString(), port.toStdString(), [this]() {
        QMetaObject::invokeMethod(this, &Lobby::on_connect_finished, Qt::QueuedConnection);
    });
    connect_task->start();
}

void Lobby::on_connect_finished() {
    connect_task->join();
    const std::unique_ptr<ConnectTask> task = std::move(connect_task);

    connect_page->set_busy(false);
    if (task->failed()) {
        QMessageBox::critical(&frame, "Error de conexion",
                              QString::fromStdString(task->error_message()));
        return;
    }

    connection = task->take_connection();
    frame.show_page(main_menu);
}

void Lobby::on_new_game_requested() {
    QMessageBox::information(&frame, "Nueva partida", "Pendiente");
}

void Lobby::on_load_game_requested() {
    std::vector<GameInfo> games;
    for (const SavedGame& saved: saved_games.load()) {
        // falta hacer hydrate: pedir al server los datos actuales de esta partida
        // cppcheck-suppress useStlAlgorithm
        games.push_back({saved.game_id, "Partida " + std::to_string(saved.game_id), 1, 4});
    }
    load_game_page->set_games(games);
    frame.show_page(load_game_page);
}

void Lobby::on_load_game_selected(uint32_t game_id) {
    // pedirle al server retomar la partida
}

void Lobby::on_list_games_requested() {
    game_list_page->set_games({{1, "Granja de Pepito", 1, 4},
                               {2, "Valle compartido", 3, 4},
                               {3, "Partida vieja", 0, 4}});
    frame.show_page(game_list_page);
}

void Lobby::on_join_requested(uint32_t game_id, const QString& code) {
    QMessageBox::information(&frame, "Unirse",
                             QString("Partida %1, codigo: %2").arg(game_id).arg(code));
}

void Lobby::on_back_to_menu_requested() { frame.show_page(main_menu); }
