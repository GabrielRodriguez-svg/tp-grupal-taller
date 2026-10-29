#ifndef MAINWINDOW_H
#define MAINWINDOW_H

#include <QMainWindow>

#include <QPropertyAnimation>
#include <QEasingCurve>

QT_BEGIN_NAMESPACE
class MapScene;
class PaletteScene;
namespace Ui {
class MainWindow;
}
QT_END_NAMESPACE

class MainWindow: public QMainWindow {
    Q_OBJECT

public:
    explicit MainWindow(QWidget* parent = nullptr);
    ~MainWindow() override;

private slots:
    void on_saveButton_clicked();

    // TilePalette
    void openTilePaletteDrawer();
    void closeTilePaletteDrawer();

    void animateTilePaletteDrawer(int targetX, QEasingCurve::Type easing);
    void loadTileset(const QString &imagePath, const QString &sheetName);

    void on_btnTileSetGround_clicked();
    void on_btnTileSetCavern_clicked();

private:
    Ui::MainWindow* ui;
    MapScene* m_mapScene;
    PaletteScene* m_paletteScene;

    // TilePalette
    bool m_isTilePaletteDrawerOpen;
    QString m_currentActiveTileSet;

protected:
    void resizeEvent(QResizeEvent *event) override; // Protected event called when window is resized manually
    void showEvent(QShowEvent *event) override;     // Protected event called when window is shown for the first time
};
#endif  // MAINWINDOW_H
