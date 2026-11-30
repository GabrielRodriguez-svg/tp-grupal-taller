#ifndef MESSAGE_DIALOG_H
#define MESSAGE_DIALOG_H

#include <QDialog>
#include <QString>

QT_BEGIN_NAMESPACE
namespace Ui {
class MessageDialog;
}
QT_END_NAMESPACE

// A message shown as a card over the editor
class MessageDialog: public QDialog {
    Q_OBJECT

public:
    // "Sí" / "No". Returns true only for "Sí": "No" is the default, so Enter and Escape don't
    // confirm
    static bool confirm(QWidget* parent, const QString& title, const QString& message);
    // Just "Aceptar" (information, warnings and errors)
    static void inform(QWidget* parent, const QString& title, const QString& message);

    ~MessageDialog() override;

private:
    MessageDialog(QWidget* parent, const QString& title, const QString& message);

    Ui::MessageDialog* ui;
};

#endif  // MESSAGE_DIALOG_H
