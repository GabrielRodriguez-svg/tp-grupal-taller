#include "ui/message_dialog.h"

#include <QLabel>
#include <QPushButton>
#include <QScrollArea>
#include <QSize>

#include "ui/overlay_dialog.h"

#include "ui_message_dialog.h"

namespace {
constexpr QSize DETAILS_SIZE(480, 180);
}  // namespace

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
    return dialog.askConfirmation();
}

bool MessageDialog::confirmWithDetails(QWidget* parent, const QString& title,
                                       const QString& message, const QStringList& details) {
    MessageDialog dialog(parent, title, message);

    QLabel* detailsLabel = new QLabel("• " + details.join("\n• "));
    detailsLabel->setWordWrap(true);
    detailsLabel->setAlignment(Qt::AlignLeft | Qt::AlignTop);

    QScrollArea* detailsArea = new QScrollArea(dialog.ui->card);
    detailsArea->setWidget(detailsLabel);
    detailsArea->setWidgetResizable(true);
    detailsArea->setFixedSize(DETAILS_SIZE);
    detailsArea->setFrameShape(QFrame::NoFrame);
    detailsArea->viewport()->setAutoFillBackground(false);
    detailsLabel->setAutoFillBackground(false);

    QVBoxLayout* cardLayout = dialog.ui->cardLayout;
    cardLayout->insertWidget(cardLayout->indexOf(dialog.ui->messageLabel) + 1, detailsArea);

    return dialog.askConfirmation();
}

bool MessageDialog::askConfirmation() {
    ui->acceptButton->setText("Sí");
    ui->cancelButton->setText("No");
    ui->acceptButton->setDefault(false);
    ui->cancelButton->setDefault(true);
    ui->cancelButton->setFocus();
    coverParentWindow(*this, *ui->card);
    return exec() == QDialog::Accepted;
}

void MessageDialog::inform(QWidget* parent, const QString& title, const QString& message) {
    MessageDialog dialog(parent, title, message);
    dialog.ui->cancelButton->hide();
    coverParentWindow(dialog, *dialog.ui->card);
    dialog.exec();
}
