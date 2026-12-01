#ifndef MAIN_WINDOW_H
#define MAIN_WINDOW_H

#include <QHash>
#include <QMainWindow>
#include <QSize>
#include <QString>
#include <QVector>

#include "catalog/asset_library.h"
#include "core/zone_type.h"
#include "io/map_serializer.h"
#include "model/map_document.h"

QT_BEGIN_NAMESPACE
class MapScene;
class QPushButton;
class TriggerManager;
class QWidget;
class AssetBrowserPanel;
class SubZoneDrawer;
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

private:
    void configureSubZoneDrawer();
    void configureAssetBrowser();
    void connectUiSignals();
    void updateUIElementsGeometry();

    void initializeZone(ZoneType type, bool createDefaultSubZone);
    QPushButton* zoneButton(ZoneType type) const;  // Button in the zone bar for each zone
    void selectZone(int index);

    void createSubZone(int zoneIndex, QSize size, bool activate = true);
    // Asks for the size of a new subzone and creates it (nothing if cancelled)
    void askAndCreateSubZone(int zoneIndex);
    // Asks for the new size of the subzone and resizes it (asks for confirmation if it gets
    // smaller)
    void askAndResizeSubZone(int zoneIndex, int subZoneId);
    void selectSubZone(int zoneIndex, int subZoneId);
    // Asks for confirmation and deletes the subzone, its scene and its triggers
    void askAndDeleteSubZone(int zoneIndex, int subZoneId);
    // Shows the subzone that replaces the active one after `deletedSubZoneId` was deleted from
    // `zoneIndex` (the one after it in the same zone, else another zone, else nothing)
    void selectSubZoneAfterDeletion(int zoneIndex, int deletedSubZoneId);
    void clearActiveSubZone();  // Nothing is shown (no subzone left in the map)
    // Connects a new scene to the trigger manager and keeps it by id
    void attachScene(int zoneIndex, int subZoneId, MapScene* scene);
    int zoneIndexOf(ZoneType type) const;  // Index in m_zones (and in the zone bar)
    Zone& documentZone(int zoneIndex);
    const Zone& documentZone(int zoneIndex) const;
    MapScene* sceneFor(int zoneIndex,
                       int subZoneId) const;  // nullptr if there is no subzone doesn't exist


    bool ensureTriggerPlacementInactive();  // Checks if a trigger is being placed. Usually called
                                            // when a incompatible action is prompted
    void startTriggerPlacement(int targetZoneIndex, int targetSubZoneId);
    // "Granja - Subzona 1", for the subzone drawer and the current subzone title
    QString subZoneLabel(int zoneIndex, int subZoneId) const;
    void updateWindowTitle();

    Ui::MainWindow* ui;
    MapScene* m_mapScene;
    AssetBrowserPanel* m_assetBrowser;
    SubZoneDrawer* m_subZoneDrawer;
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
    QString m_lastMapSaveDirectory;

    bool m_hasCenteredMapView;

protected:
    void resizeEvent(QResizeEvent* event)
            override;  // Protected event called when window is resized manually
    void showEvent(QShowEvent* event)
            override;  // Protected event called when window is shown for the first time
};
#endif  // MAIN_WINDOW_H
