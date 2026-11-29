#ifndef MAIN_MENU_H
#define MAIN_MENU_H

#include <QMainWindow>
#include <QString>

QT_BEGIN_NAMESPACE
namespace Ui {
class MainMenu;
}
QT_END_NAMESPACE

class MainMenu: public QMainWindow {
    Q_OBJECT

public:
    explicit MainMenu(QWidget* parent = nullptr);
    ~MainMenu() override;

private slots:
    void onNewMapClicked();
    void onLoadMapClicked();

private:
    Ui::MainMenu* ui;
};

#endif  // MAIN_MENU_H
