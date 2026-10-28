#include "connect_window.h"

#include <QGridLayout>
#include <QLabel>
#include <QLineEdit>
#include <QVBoxLayout>

#include "image_button.h"

namespace {
constexpr int PANEL_WIDTH = 560;
constexpr int PANEL_HEIGHT = 520;
constexpr int FIELD_WIDTH = 240;
constexpr int INPUT_HEIGHT = 44;
constexpr int BUTTON_HEIGHT = 64;
constexpr int LOGO_FORM_SPACING = 24;
constexpr int FORM_SPACING = 12;
constexpr int BUTTON_TOP_SPACING = 16;
constexpr int SIDE_COLUMNS_STRETCH = 1;
}  // namespace

ConnectWindow::ConnectWindow(QWidget* parent):
        LobbyWindow(parent),
        host_input(new QLineEdit("localhost", this)),
        port_input(new QLineEdit("8080", this)),
        connect_button(new ImageButton(":/button.png", "CONECTARSE", this)) {
    setWindowTitle("Stardew Valley");

    QVBoxLayout* inner = build_panel(PANEL_WIDTH, PANEL_HEIGHT);
    QWidget* panel = inner->parentWidget();

    QLabel* host_label = new QLabel("IP", panel);
    QLabel* port_label = new QLabel("PUERTO", panel);

    host_input->setFixedSize(FIELD_WIDTH, INPUT_HEIGHT);
    port_input->setFixedSize(FIELD_WIDTH, INPUT_HEIGHT);
    connect_button->setFixedSize(FIELD_WIDTH, BUTTON_HEIGHT);

    QGridLayout* form = new QGridLayout();
    form->setHorizontalSpacing(FORM_SPACING);
    form->setVerticalSpacing(FORM_SPACING);
    form->setColumnStretch(0, SIDE_COLUMNS_STRETCH);
    form->setColumnStretch(2, SIDE_COLUMNS_STRETCH);
    form->addWidget(host_label, 0, 0, Qt::AlignRight | Qt::AlignVCenter);
    form->addWidget(host_input, 0, 1);
    form->addWidget(port_label, 1, 0, Qt::AlignRight | Qt::AlignVCenter);
    form->addWidget(port_input, 1, 1);

    inner->addSpacing(LOGO_FORM_SPACING);
    inner->addStretch();
    inner->addLayout(form);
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
