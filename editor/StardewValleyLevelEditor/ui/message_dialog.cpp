#include "ui/message_dialog.h"

#include <QPushButton>

#include "ui/overlay_dialog.h"

#include "ui_message_dialog.h"

MessageDialog::MessageDialog(QWidget* parent, const QString& title, const QString& message):
        QDialog(parent), ui(new Ui::MessageDialog) {
    ui->setupUi(this);
    setWindowTitle(title);
    ui->titleLabel->setText(title);
    ui->messageLabel->setText(message);

    connect(ui->acceptButton, &QPushButton::clicked, this, &QDialog::accept);
    connect(ui->cancelButton, &QPushButton::clicked, this, &QDialog::reject);
}

MessageDialog::~MessageDialog() { delete ui; }

bool MessageDialog::confirm(QWidget* parent, const QString& title, const QString& message) {
    MessageDialog dialog(parent, title, message);
    dialog.ui->acceptButton->setText("Sí");
    dialog.ui->cancelButton->setText("No");
    dialog.ui->acceptButton->setDefault(false);
    dialog.ui->cancelButton->setDefault(true);
    dialog.ui->cancelButton->setFocus();
    coverParentWindow(dialog, *dialog.ui->card);
    return dialog.exec() == QDialog::Accepted;
}

void MessageDialog::inform(QWidget* parent, const QString& title, const QString& message) {
    MessageDialog dialog(parent, title, message);
    dialog.ui->cancelButton->hide();
    coverParentWindow(dialog, *dialog.ui->card);
    dialog.exec();
}
