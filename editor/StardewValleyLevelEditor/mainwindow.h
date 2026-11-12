#ifndef MAINWINDOW_H
#define MAINWINDOW_H

#include <QEasingCurve>
#include <QList>
#include <QMainWindow>
#include <QMap>
#include <QPair>
#include <QPoint>
#include <QPropertyAnimation>
#include <QString>

QT_BEGIN_NAMESPACE
class MapScene;
class QWidget;
class TilesetScene;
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

    // Asset browser
    void openAssetBrowser();
    void closeAssetBrowser();

    void animateAssetBrowser(int targetX, QEasingCurve::Type easing);
    void showAssetCategory(const QString& categoryName);
    void setTilesetZoom(int zoomPercent);
    void setMapZoomPreset(int zoomPercent);
    void zoomMapIn();
    void zoomMapOut();

    void on_btnCategoryGround_clicked();
    void on_btnCategoryVegetation_clicked();
    void on_btnCategoryCavern_clicked();
    void on_btnCategoryStructures_clicked();

private:
    void displayCategorySpritesheets(const QString& categoryName);
    void updateUIElementsGeometry();
    void setMapZoom(int zoomPercent, const QPoint& anchorPosition);
    void zoomMapBySteps(int steps, const QPoint& anchorPosition);

    using TilesetSource = QPair<QString, QString>;
    using TilesetRow = QList<TilesetSource>;

    Ui::MainWindow* ui;
    MapScene* m_mapScene;
    TilesetScene* m_tilesetScene;
    QMap<QString, QList<TilesetRow>> m_categoryTilesets;

    // Asset-browser state
    bool m_isAssetBrowserOpen;
    QString m_currentAssetCategory;
    bool m_hasCenteredMapView;
    int m_mapZoomPercent;
    int m_pendingWheelZoomDelta;
    bool m_isMapPanning;
    QPoint m_lastMapPanPosition;

protected:
    bool eventFilter(QObject* watched, QEvent* event) override;
    void resizeEvent(QResizeEvent* event)
            override;  // Protected event called when window is resized manually
    void showEvent(QShowEvent* event)
            override;  // Protected event called when window is shown for the first time
};
#endif  // MAINWINDOW_H
