#include "connect_window.h"

#include <QFormLayout>
#include <QLineEdit>
#include <QPushButton>

ConnectWindow::ConnectWindow(QWidget* parent):
        LobbyWindow(parent),
        host_input(new QLineEdit("localhost", this)),
        port_input(new QLineEdit("8080", this)),
        connect_button(new QPushButton("Conectar", this)) {
    setWindowTitle("Conectar");

    QFormLayout* form = new QFormLayout();
    form->addRow("IP:", host_input);
    form->addRow("Puerto:", port_input);
    form->addRow(connect_button);

    content->addStretch();
    content->addLayout(form);

    connect(connect_button, &QPushButton::clicked, this,
            [this]() { emit connect_requested(host_input->text(), port_input->text()); });
}

void ConnectWindow::set_busy(bool busy) {
    host_input->setEnabled(!busy);
    port_input->setEnabled(!busy);
    connect_button->setEnabled(!busy);
    connect_button->setText(busy ? "Conectando..." : "Conectar");
}
