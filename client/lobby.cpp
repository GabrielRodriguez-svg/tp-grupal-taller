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
        return;  // ya hay un intento en curso
    }

    connect_window.set_busy(true);
    connect_task = std::make_unique<ConnectTask>(host.toStdString(), port.toStdString(), [this]() {
        // Se ejecuta en el hilo de trabajo: solo agenda el resultado en el hilo de la interfaz
        QMetaObject::invokeMethod(this, &Lobby::on_connect_finished, Qt::QueuedConnection);
    });
    connect_task->start();
}

void Lobby::on_connect_finished() {
    connect_task->join();
    const std::unique_ptr<ConnectTask> task = std::move(connect_task);

    connect_window.set_busy(false);
    if (task->failed()) {
        QMessageBox::critical(&connect_window, "Error de conexion",
                              QString::fromStdString(task->error_message()));
        return;
    }

    connection = task->take_connection();
    main_menu = std::make_unique<MainMenuWindow>();
    connect_window.hide();
    main_menu->show();
}
