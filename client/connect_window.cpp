#include "connect_window.h"

#include <QLineEdit>
#include <QVBoxLayout>

#include "image_button.h"

namespace {
constexpr int PANEL_WIDTH = 560;
constexpr int PANEL_HEIGHT = 540;
constexpr int FIELD_WIDTH = 240;
constexpr int INPUT_HEIGHT = 40;
constexpr int BUTTON_HEIGHT = 64;
constexpr int LOGO_FORM_SPACING = 16;
constexpr int FORM_SPACING = 10;
constexpr int BUTTON_TOP_SPACING = 14;
}  // namespace

ConnectWindow::ConnectWindow(QWidget* parent):
        LobbyWindow(parent),
        host_input(new QLineEdit("localhost", this)),
        port_input(new QLineEdit("8080", this)),
        connect_button(new ImageButton(":/button.png", "CONECTARSE", this)) {
    setWindowTitle("Stardew Valley");

    QVBoxLayout* inner = build_panel(PANEL_WIDTH, PANEL_HEIGHT);

    host_input->setFixedSize(FIELD_WIDTH, INPUT_HEIGHT);
    host_input->setAlignment(Qt::AlignCenter);
    port_input->setFixedSize(FIELD_WIDTH, INPUT_HEIGHT);
    port_input->setAlignment(Qt::AlignCenter);
    connect_button->setFixedSize(FIELD_WIDTH, BUTTON_HEIGHT);

    inner->addSpacing(LOGO_FORM_SPACING);
    inner->addStretch();
    add_field(inner, "IP", host_input);
    inner->addSpacing(FORM_SPACING);
    add_field(inner, "PUERTO", port_input);
    inner->addSpacing(BUTTON_TOP_SPACING);
    inner->addWidget(connect_button, 0, Qt::AlignHCenter);

    connect(connect_button, &ImageButton::clicked, this,
            [this]() { emit connect_requested(host_input->text(), port_input->text()); });
}

void ConnectWindow::set_busy(bool busy) {
    host_input->setEnabled(!busy);
    port_input->setEnabled(!busy);
    connect_button->setEnabled(!busy);
    connect_button->setText(busy ? "CONECTANDO..." : "CONECTARSE");
}
