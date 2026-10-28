#include "connect_window.h"

#include <QDebug>
#include <QFormLayout>
#include <QLineEdit>
#include <QPushButton>

ConnectWindow::ConnectWindow(QWidget* parent):
        QWidget(parent),
        host_input(new QLineEdit("localhost", this)),
        port_input(new QLineEdit("8080", this)) {
    setWindowTitle("Conectar");

    QFormLayout* layout = new QFormLayout(this);
    layout->addRow("IP:", host_input);
    layout->addRow("Puerto:", port_input);

    QPushButton* connect_button = new QPushButton("Conectar", this);
    layout->addRow(connect_button);

    connect(connect_button, &QPushButton::clicked, this, &ConnectWindow::on_connect_clicked);
}

void ConnectWindow::on_connect_clicked() {
    qDebug() << "Conectar a" << host_input->text() << port_input->text();
}
