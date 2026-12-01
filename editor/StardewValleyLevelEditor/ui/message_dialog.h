#ifndef MESSAGE_DIALOG_H
#define MESSAGE_DIALOG_H

#include <QDialog>
#include <QString>
#include <QStringList>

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
    // Like confirm but with a scrollable list of details under the message (one item per line)
    static bool confirmWithDetails(QWidget* parent, const QString& title, const QString& message,
                                   const QStringList& details);
    // Just "Aceptar" (information, warnings and errors)
    static void inform(QWidget* parent, const QString& title, const QString& message);

    ~MessageDialog() override;

private:
    MessageDialog(QWidget* parent, const QString& title, const QString& message);

    // Shows the dialog with "Sí" / "No" and waits (True for "Sí")
    bool askConfirmation();

    Ui::MessageDialog* ui;
};

#endif  // MESSAGE_DIALOG_H
