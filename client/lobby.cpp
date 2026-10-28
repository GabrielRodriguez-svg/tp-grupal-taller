#include "lobby.h"

#include <QMessageBox>
#include <utility>

#include "connect_window.h"
#include "join_game_window.h"
#include "main_menu_window.h"

Lobby::Lobby():
        connection(),
        frame(),
        connect_page(new ConnectWindow()),
        main_menu(new MainMenuWindow()),
        join_game_page(new JoinGameWindow()),
        connect_task() {
    frame.add_page(connect_page);
    frame.add_page(main_menu);
    frame.add_page(join_game_page);

    connect(connect_page, &ConnectWindow::connect_requested, this, &Lobby::on_connect_requested);
    connect(main_menu, &MainMenuWindow::new_game_requested, this, &Lobby::on_new_game_requested);
    connect(main_menu, &MainMenuWindow::load_game_requested, this, &Lobby::on_load_game_requested);
    connect(main_menu, &MainMenuWindow::join_game_requested, this, &Lobby::on_join_game_requested);
    connect(join_game_page, &JoinGameWindow::code_submitted, this, &Lobby::on_join_code_submitted);
    connect(join_game_page, &JoinGameWindow::back_requested, this, &Lobby::on_join_back_requested);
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
    QMessageBox::information(&frame, "Cargar partida", "Pendiente");
}

void Lobby::on_join_game_requested() {
    join_game_page->clear();
    frame.show_page(join_game_page);
}

void Lobby::on_join_code_submitted(const QString& code) {
    QMessageBox::information(&frame, "Unirse", "Codigo: " + code);
}

void Lobby::on_join_back_requested() { frame.show_page(main_menu); }
