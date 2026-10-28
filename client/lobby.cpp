#include "lobby.h"

#include <QMessageBox>
#include <exception>
#include <string>

Lobby::Lobby(): connection(), connect_window(), main_menu() {
    connect(&connect_window, &ConnectWindow::connect_requested, this, &Lobby::on_connect_requested);
}

void Lobby::start() { connect_window.show(); }

void Lobby::on_connect_requested(const QString& host, const QString& port) {
    try {
        const std::string host_str = host.toStdString();
        const std::string port_str = port.toStdString();
        connection = std::make_unique<Connection>(Socket(host_str.c_str(), port_str.c_str()));
    } catch (const std::exception& e) {
        QMessageBox::critical(&connect_window, "Error de conexión", QString::fromUtf8(e.what()));
        return;
    }

    main_menu = std::make_unique<MainMenuWindow>();
    connect_window.hide();
    main_menu->show();
}
