#include "lobby.h"

#include <QMessageBox>
#include <QMetaObject>
#include <string>
#include <utility>

Lobby::Lobby(): connection(), connect_window(), main_menu(), connect_task() {
    connect(&connect_window, &ConnectWindow::connect_requested, this, &Lobby::on_connect_requested);
}

Lobby::~Lobby() {
    if (connect_task) {
        connect_task->join();
    }
}

void Lobby::start() { connect_window.show(); }

void Lobby::on_connect_requested(const QString& host, const QString& port) {
    if (connect_task) {
        return;
    }

    connect_window.set_busy(true);
    connect_task = std::make_unique<ConnectTask>(host.toStdString(), port.toStdString(), [this]() {
        QMetaObject::invokeMethod(this, &Lobby::on_connect_finished, Qt::QueuedConnection);
    });
    connect_task->start();
}

void Lobby::on_connect_finished() {
    connect_task->join();
    const std::unique_ptr<ConnectTask> task = std::move(connect_task);

    connect_window.set_busy(false);
    if (task->failed()) {
        QMessageBox::critical(&connect_window, "Error de conexión",
                              QString::fromStdString(task->error_message()));
        return;
    }

    connection = task->take_connection();
    main_menu = std::make_unique<MainMenuWindow>();
    connect(main_menu.get(), &MainMenuWindow::new_game_requested, this,
            &Lobby::on_new_game_requested);
    connect(main_menu.get(), &MainMenuWindow::load_game_requested, this,
            &Lobby::on_load_game_requested);
    connect(main_menu.get(), &MainMenuWindow::join_game_requested, this,
            &Lobby::on_join_game_requested);
    connect_window.hide();
    main_menu->show();
}

void Lobby::on_new_game_requested() {
    QMessageBox::information(main_menu.get(), "Nueva partida", "Pendiente");
}

void Lobby::on_load_game_requested() {
    QMessageBox::information(main_menu.get(), "Cargar partida", "Pendiente");
}

void Lobby::on_join_game_requested() {
    QMessageBox::information(main_menu.get(), "Unirse con código", "Pendiente");
}
