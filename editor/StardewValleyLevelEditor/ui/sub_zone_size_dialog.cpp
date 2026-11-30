#include "ui/sub_zone_size_dialog.h"

#include <QPushButton>
#include <QSpinBox>

#include "core/editor_config.h"

#include "ui_sub_zone_size_dialog.h"

SubZoneSizeDialog::SubZoneSizeDialog(QWidget* parent, const QString& title, QSize initialSize):
        QDialog(parent), ui(new Ui::SubZoneSizeDialog) {
    ui->setupUi(this);
    setWindowTitle(title);
    ui->titleLabel->setText(title);

    setWindowFlags(Qt::Dialog | Qt::FramelessWindowHint);
    setAttribute(Qt::WA_TranslucentBackground);
    if (parent) {
        setGeometry(parent->window()->geometry());
    }

    for (QSpinBox* spinBox: {ui->widthSpinBox, ui->heightSpinBox}) {
        spinBox->setRange(EditorConfig::MIN_SUBZONE_SIDE, EditorConfig::MAX_SUBZONE_SIDE);
    }
    ui->widthSpinBox->setValue(initialSize.width());
    ui->heightSpinBox->setValue(initialSize.height());
    ui->widthSpinBox->selectAll();

    connect(ui->acceptButton, &QPushButton::clicked, this, &QDialog::accept);
    connect(ui->cancelButton, &QPushButton::clicked, this, &QDialog::reject);
}

SubZoneSizeDialog::~SubZoneSizeDialog() { delete ui; }

std::optional<QSize> SubZoneSizeDialog::ask(QWidget* parent, const QString& title,
                                            QSize initialSize) {
    SubZoneSizeDialog dialog(parent, title, initialSize);
    if (dialog.exec() != QDialog::Accepted) {
        return std::nullopt;
    }
    return dialog.chosenSize();
}

QSize SubZoneSizeDialog::chosenSize() const {
    return QSize(ui->widthSpinBox->value(), ui->heightSpinBox->value());
}
