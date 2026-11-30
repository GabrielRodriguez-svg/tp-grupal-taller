#ifndef MAIN_WINDOW_H
#define MAIN_WINDOW_H

#include <QEasingCurve>
#include <QHash>
#include <QMainWindow>
#include <QPoint>
#include <QPropertyAnimation>
#include <QRect>
#include <QString>
#include <QVector>

#include "catalog/asset_library.h"
#include "core/zone_type.h"
#include "io/map_serializer.h"
#include "model/map_document.h"

QT_BEGIN_NAMESPACE
class MapScene;
class QPushButton;
class QTimer;
class TriggerManager;
class QWidget;
class AssetBrowserScene;
class BrushState;
namespace Ui {
class MainWindow;
}
QT_END_NAMESPACE

class MainWindow: public QMainWindow {
    Q_OBJECT

public:
    explicit MainWindow(const QString& mapName = "Nuevo mapa", bool createDefaultSubZones = true,
                        QWidget* parent = nullptr);
    ~MainWindow() override;

    bool loadMapFromFile(const QString& mapFilePath, QString& errorMessage);

private slots:
    void saveMap();
    void returnToMainMenu();

    void handleLayerChanged(int layer);

    // Asset browser
    void openAssetBrowser();
    void closeAssetBrowser();
    void animateAssetBrowser(int targetX, QEasingCurve::Type easing);
    void showAssetCategory(const QString& categoryName);
    void setTilesetZoom(int zoomPercent);

    // Map Zoom
    void setMapZoomPreset(int zoomPercent);
    void zoomMapIn();
    void zoomMapOut();

    void on_btnCategoryTerrain_clicked();
    void on_btnCategoryTerrainDecoration_clicked();
    void on_btnCategoryDungeon_clicked();
    void on_btnCategoryInterior_clicked();
    void on_btnCategoryStructures_clicked();

private:
    void configureMapView();
    void configureSubZoneDrawer();
    void configureAssetBrowser();
    void configureTilesetView();
    void connectUiSignals();
    void displayCategoryTilesets(const QString& categoryName);
    void updateUIElementsGeometry();
    void setMapZoom(int zoomPercent, const QPoint& anchorPosition);
    void zoomMapBySteps(int steps, const QPoint& anchorPosition);

    void initializeZone(ZoneType type, bool createDefaultSubZone);
    QPushButton* zoneButton(ZoneType type) const;  // Button in the zone bar for each zone
    void selectZone(int index);

    void createSubZone(int zoneIndex, bool activate = true);
    void selectSubZone(int zoneIndex, int subZoneId);
    // Connects a new scene to the trigger manager and keeps it by id
    void attachScene(int zoneIndex, int subZoneId, MapScene* scene);
    Zone& documentZone(int zoneIndex);
    const Zone& documentZone(int zoneIndex) const;
    MapScene* sceneFor(int zoneIndex,
                       int subZoneId) const;  // nullptr if there is no subzone doesn't exist

    void populateSubZoneButtons(int zoneIndex);
    void showSubZoneDrawer(int zoneIndex);
    void hideSubZoneDrawer();
    void hideSubZoneDrawerIfPointerOutside();
    QRect subZoneDrawerGeometry(int zoneIndex) const;

    bool ensureTriggerPlacementInactive();  // Checks if a trigger is being placed. Usually called
                                            // when a incompatible action is prompted
    void startTriggerPlacement(int targetZoneIndex, int targetSubZoneId);
    QString subZoneLabel(int zoneIndex, int subZoneId) const;  // To show inside each trigger box
    // Gives every trigger of the document to the trigger manager, which creates its markers (image
    // of trigger). Used after loading a map
    void registerDocumentTriggers();
    void updateWindowTitle();

    Ui::MainWindow* ui;
    MapScene* m_mapScene;
    AssetBrowserScene* m_assetBrowserScene;
    BrushState* m_brushState;  // The brush shared by every scene
    TriggerManager* m_triggerManager;
    AssetLibrary m_assets;

    // The map being edited. The scenes in m_zones draw its subzones
    MapDocument m_document;

    // What the window keeps for each zone: its button and the scene that draws each subzone.
    // The subzones themselves (and their order) come from m_document.
    struct ZoneView {
        ZoneType type;
        QPushButton* button;
        QHash<int, MapScene*> scenes;  // Subzone id -> scene
    };
    QVector<ZoneView> m_zones;
    int m_activeZoneIndex;

    int m_activeSubZoneId;
    int m_subZoneDrawerZoneIndex;
    bool m_isSubZoneDrawerOpen;
    QPropertyAnimation* m_subZoneDrawerAnimation;
    QTimer* m_subZoneDrawerCloseTimer;
    QString m_lastMapSaveDirectory;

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
#endif  // MAIN_WINDOW_H
