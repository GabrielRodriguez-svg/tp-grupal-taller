#ifndef SUB_ZONE_SIZE_DIALOG_H
#define SUB_ZONE_SIZE_DIALOG_H

#include <QDialog>
#include <QSize>
#include <QString>
#include <optional>

QT_BEGIN_NAMESPACE
namespace Ui {
class SubZoneSizeDialog;
}
QT_END_NAMESPACE

// Asks for the width and height of a subzone (in tiles)
// Used when a subzone is created and when it is resized.
class SubZoneSizeDialog: public QDialog {
    Q_OBJECT

public:
    // Shows the dialog. Returns the chosen size, or nullopt if cancelled
    static std::optional<QSize> ask(QWidget* parent, const QString& title, QSize initialSize);

    ~SubZoneSizeDialog() override;

private:
    SubZoneSizeDialog(QWidget* parent, const QString& title, QSize initialSize);

    QSize chosenSize() const;

    Ui::SubZoneSizeDialog* ui;
};

#endif  // SUB_ZONE_SIZE_DIALOG_H
