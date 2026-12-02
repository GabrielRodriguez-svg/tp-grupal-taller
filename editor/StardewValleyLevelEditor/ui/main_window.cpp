#include "ui/main_window.h"

#include <QFileDialog>
#include <QList>
#include <QPair>
#include <QPushButton>
#include <QScrollBar>
#include <QShortcut>
#include <memory>
#include <optional>
#include <utility>
#include <vector>

#include "core/editor_config.h"
#include "core/editor_paths.h"
#include "model/map_validator.h"
#include "scene/map_scene.h"
#include "tools/brush_state.h"
#include "tools/trigger_manager.h"
#include "ui/asset_browser_panel.h"
#include "ui/main_menu.h"
#include "ui/map_view.h"
#include "ui/message_dialog.h"
#include "ui/sub_zone_drawer.h"
#include "ui/sub_zone_size_dialog.h"

#include "ui_main_window.h"

MainWindow::MainWindow(const QString& mapName, bool createDefaultSubZones, QWidget* parent):
        QMainWindow(parent),
        ui(new Ui::MainWindow),
        m_mapScene(nullptr),
        m_assetBrowser(nullptr),
        m_subZoneDrawer(nullptr),
        m_brushState(nullptr),
        m_triggerManager(nullptr),
        m_activeZoneIndex(-1),
        m_activeSubZoneId(-1),
        m_lastMapSaveDirectory(),
        m_hasCenteredMapView(false) {

    ui->setupUi(this);
    m_document.setName(mapName.trimmed().isEmpty() ? QString("Nuevo mapa") : mapName.trimmed());

    m_triggerManager = new TriggerManager(
            m_document,
            [this](ZoneType zone, int subZoneId) { return sceneFor(zoneIndexOf(zone), subZoneId); },
            this);
    m_brushState = new BrushState(this);

    configureSubZoneDrawer();
    configureAssetBrowser();
    for (const ZoneInfo& info: ALL_ZONES) {
        initializeZone(info.type, createDefaultSubZones);
    }
    if (createDefaultSubZones) {
        selectZone(0);  // Select the first zone (Farm) by default
    }

    connectUiSignals();
    updateWindowTitle();
}
MainWindow::~MainWindow() { delete ui; }

void MainWindow::configureSubZoneDrawer() {
    SubZoneDrawer::Widgets widgets;
    widgets.drawer = ui->subZoneDrawerWidget;
    widgets.scrollArea = ui->scrollArea;
    widgets.rowsWidget = ui->subZonesSelectionButtonsWidget;
    widgets.drawerLayout = ui->subZoneDrawerLayout;
    widgets.addSubZoneButton = ui->addSubZoneButton;
    widgets.container = ui->centralwidget;
    for (const ZoneInfo& info: ALL_ZONES) {
        widgets.zoneButtons.append({zoneButton(info.type), info.type});
    }
    m_subZoneDrawer = new SubZoneDrawer(m_document, widgets, this);

    // The drawer tells what was clicked, the window checks that it can be done now
    connect(m_subZoneDrawer, &SubZoneDrawer::subZoneSelected, this,
            [this](ZoneType zone, int subZoneId) {
                if (!ensureTriggerPlacementInactive()) {
                    return;
                }
                selectSubZone(zoneIndexOf(zone), subZoneId);
                m_subZoneDrawer->hide();
            });
    connect(m_subZoneDrawer, &SubZoneDrawer::triggerRequested, this,
            [this](ZoneType zone, int subZoneId) {
                startTriggerPlacement(zoneIndexOf(zone), subZoneId);
            });
    // These open a dialog over the window, so the drawer doesn't notice the mouse leaving it: it
    // stays visible while the user decides and is closed after the answer
    connect(m_subZoneDrawer, &SubZoneDrawer::addSubZoneRequested, this, [this](ZoneType zone) {
        askAndCreateSubZone(zoneIndexOf(zone));
        m_subZoneDrawer->hide();
    });
    connect(m_subZoneDrawer, &SubZoneDrawer::dimensionsRequested, this,
            [this](ZoneType zone, int subZoneId) {
                askAndResizeSubZone(zoneIndexOf(zone), subZoneId);
                m_subZoneDrawer->hide();
            });
    connect(m_subZoneDrawer, &SubZoneDrawer::deleteRequested, this,
            [this](ZoneType zone, int subZoneId) {
                askAndDeleteSubZone(zoneIndexOf(zone), subZoneId);
                m_subZoneDrawer->hide();
            });
}

void MainWindow::configureAssetBrowser() {
    QString errorMessage;
    if (!m_assets.loadDefault(errorMessage)) {
        MessageDialog::inform(this, "Error en el catálogo de assets", errorMessage);
    }

    const AssetBrowserPanel::Widgets widgets{
            ui->assetBrowserDrawer,
            ui->assetCategoryFrame,
            ui->categoryButtonsWidget,
            ui->tilesetView,
            ui->tilesetZoomSlider,
            ui->tilesetZoomLabel,
            {{ui->btnCategoryTerrain, "Terrain"},
             {ui->btnCategoryTerrainDecoration, "TerrainDecoration"},
             {ui->btnCategoryInterior, "Interior"},
             {ui->btnCategoryDungeon, "Dungeon"},
             {ui->btnCategoryStructures, "Structures"},
             {ui->btnCategoryTown, "Town"}},
    };
    m_assetBrowser = new AssetBrowserPanel(m_assets, *m_brushState, widgets, this);
}

void MainWindow::connectUiSignals() {
    // Keys only reach the widget with the focus, and the map view only takes it when clicked: after
    // choosing a tile the focus is in the asset browser. So Escape is caught by the whole window
    // and sent to the scene shown (drops the brush, or cancels the trigger being placed)
    QShortcut* escapeShortcut = new QShortcut(QKeySequence(Qt::Key_Escape), this);
    connect(escapeShortcut, &QShortcut::activated, this, [this]() {
        if (m_mapScene) {
            m_mapScene->handleKey(Qt::Key_Escape);
        }
    });

    connect(ui->layerComboBox, &QComboBox::currentIndexChanged, this,
            &MainWindow::handleLayerChanged);
    connect(ui->collisionsButton, &QPushButton::toggled, this, [this](bool checked) {
        if (m_mapScene) {
            m_mapScene->setCollisionsVisible(checked);
        }
    });

    connect(ui->mapView, &MapView::zoomChanged, this, [this](int zoomPercent) {
        ui->mapViewZoomLabel->setText(QString("%1%").arg(zoomPercent));
    });
    const QList<QPair<QPushButton*, int>> zoomPresets = {
            {ui->btn25PercentMapViewZoom, 25},   {ui->btn50PercentMapViewZoom, 50},
            {ui->btn100PercentMapViewZoom, 100}, {ui->btn150PercentMapViewZoom, 150},
            {ui->btn200PercentMapViewZoom, 200},
    };
    for (const QPair<QPushButton*, int>& preset: zoomPresets) {
        connect(preset.first, &QPushButton::clicked, this, [this, zoomPercent = preset.second]() {
            ui->mapView->setZoomPercent(zoomPercent);
        });
    }
    connect(ui->btnMapViewZoomIn, &QPushButton::clicked, this,
            [this]() { ui->mapView->zoomBy(1); });
    connect(ui->btnMapViewZoomOut, &QPushButton::clicked, this,
            [this]() { ui->mapView->zoomBy(-1); });
    connect(ui->saveButton, &QPushButton::clicked, this, &MainWindow::saveMap);
    connect(ui->exitButton, &QPushButton::clicked, this, &MainWindow::returnToMainMenu);
    connect(m_triggerManager, &TriggerManager::layerChangeRequested, ui->layerComboBox,
            &QComboBox::setCurrentIndex);
    connect(m_triggerManager, &TriggerManager::subZoneChangeRequested, this,
            [this](ZoneType zone, int subZoneId) { selectSubZone(zoneIndexOf(zone), subZoneId); });
    connect(m_triggerManager, &TriggerManager::errorOccurred, this,
            [this](const QString& message) { MessageDialog::inform(this, "Trigger", message); });
    ui->mapView->setZoomPercent(ui->mapView->zoomPercent());  // Applies the initial zoom
}

void MainWindow::handleLayerChanged(int layer) {
    // If the user changes layer while a trigger placement is active, cancel the placement
    if (m_triggerManager->isPlacementActive() && layer != EditorConfig::TRIGGER_LAYER) {
        m_triggerManager->cancelPlacement();
    }

    if (m_mapScene) {
        m_mapScene->setCurrentLayer(layer);
    }
}

void MainWindow::resizeEvent(QResizeEvent* event) {
    QMainWindow::resizeEvent(event);

    updateUIElementsGeometry();
}

void MainWindow::updateUIElementsGeometry() {
    ui->mapView->setGeometry(0, 0, width(), height());

    int rightScrollBarWidth = ui->mapView->verticalScrollBar()->isVisible() ?
                                      ui->mapView->verticalScrollBar()->width() :
                                      0;
    int bottomScrollBarHeight = ui->mapView->horizontalScrollBar()->isVisible() ?
                                        ui->mapView->horizontalScrollBar()->height() :
                                        0;

    int topBarHeight = ui->topBarWidget->height();
    ui->topBarWidget->setGeometry(0, 0, ui->topBarWidget->sizeHint().width(), topBarHeight);

    int stripY = topBarHeight;
    int drawerHeight = height() - stripY - bottomScrollBarHeight;

    m_assetBrowser->placeDrawer(stripY, drawerHeight);

    // Same row as the top bar buttons
    ui->layersWidget->setGeometry(width() - ui->layersWidget->width() - rightScrollBarWidth, 0,
                                  ui->layersWidget->width(), ui->layersWidget->height());

    int allZoneButtonsLength = ui->zoneFarmButton->width() + ui->zoneHouseButton->width() +
                               ui->zoneVillageButton->width() + ui->zoneDungeonButton->width() +
                               ui->zoneCommunityCenterButton->width();
    int zoneBarWidth = qMin(allZoneButtonsLength + 50, width() - 20);
    ui->zoneSelectorWidget->setGeometry(
            (width() - zoneBarWidth) / 2,
            height() - bottomScrollBarHeight - ui->zoneSelectorWidget->height() - 12, zoneBarWidth,
            ui->zoneSelectorWidget->height());

    m_subZoneDrawer->updateGeometry();

    ui->currentSubZoneLabel->setGeometry(width() / 2 - ui->currentSubZoneLabel->width() / 2,
                                         (topBarHeight - ui->currentSubZoneLabel->height()) / 2,
                                         ui->currentSubZoneLabel->width(),
                                         ui->currentSubZoneLabel->height());

    ui->mapViewZoomWidget->setGeometry(
            width() - ui->mapViewZoomWidget->width() - rightScrollBarWidth,
            height() - ui->mapViewZoomWidget->height() - bottomScrollBarHeight,
            ui->mapViewZoomWidget->width(), ui->mapViewZoomWidget->height());

    // Center map
    QPointF sceneCenter = ui->mapView->mapToScene(ui->mapView->viewport()->rect().center());
    ui->mapView->centerOn(sceneCenter);
}

void MainWindow::showEvent(QShowEvent* event) {
    QMainWindow::showEvent(event);

    updateUIElementsGeometry();

    // Initially center the map view on the map's center when the window is first shown
    if (!m_hasCenteredMapView) {
        ui->mapView->centerOnMap();
        m_hasCenteredMapView = true;
    }
}

void MainWindow::updateWindowTitle() {
    setWindowTitle(QString("Editor de Niveles - %1").arg(m_document.name()));
}

void MainWindow::returnToMainMenu() {
    if (!ensureTriggerPlacementInactive()) {
        return;
    }

    if (!MessageDialog::confirm(this, "Volver al menú principal",
                                "¿Deseas volver al menú principal? Los cambios no guardados se "
                                "perderán.")) {
        return;
    }

    MainMenu* menu = new MainMenu();
    menu->setAttribute(Qt::WA_DeleteOnClose);
    menu->show();
    close();
}

void MainWindow::saveMap() {
    if (!ensureTriggerPlacementInactive()) {
        return;
    }

    const QStringList problems = MapValidator::validateMap(m_document, m_assets);
    if (!problems.isEmpty() &&
        !MessageDialog::confirmWithDetails(this, "Mapa incompleto",
                                           "Al mapa le falta lo siguiente para poder usarse en el "
                                           "juego. ¿Guardar de todas formas?",
                                           problems)) {
        return;
    }

    const QString initialDirectory = m_lastMapSaveDirectory.isEmpty() ?
                                             EditorPaths::mapsDirectory() :
                                             m_lastMapSaveDirectory;
    const QString outputDirectory = QFileDialog::getExistingDirectory(
            this, "Seleccionar carpeta para guardar el mapa", initialDirectory,
            QFileDialog::ShowDirsOnly | QFileDialog::DontResolveSymlinks);
    if (outputDirectory.isEmpty()) {
        return;
    }

    QString errorMessage;
    if (!MapSerializer::saveMap(outputDirectory, m_document, m_assets, errorMessage)) {
        MessageDialog::inform(this, "Error",
                              QString("No se pudo guardar el mapa: %1").arg(errorMessage));
        return;
    }

    m_lastMapSaveDirectory = outputDirectory;
    MessageDialog::inform(
            this, "Éxito",
            QString("El mapa \"%1\" se guardó correctamente.").arg(m_document.name()));
}

bool MainWindow::loadMapFromFile(const QString& mapFilePath, QString& errorMessage) {
    LoadedMapData loadedData;
    if (!MapSerializer::loadMap(mapFilePath, m_assets, loadedData, errorMessage)) {
        return false;
    }
    m_document = std::move(loadedData.document);

    // One scene for every loaded subzone
    int unresolvedTileCount = 0;
    for (int zoneIndex = 0; zoneIndex < m_zones.size(); ++zoneIndex) {
        for (const std::unique_ptr<SubZone>& subZone: documentZone(zoneIndex).subZones()) {
            MapScene* scene = new MapScene(*subZone, m_assets, *m_brushState, this);
            unresolvedTileCount += scene->redrawFromSubZone();
            attachScene(zoneIndex, subZone->id(), scene);
        }
    }

    m_triggerManager->rebuildAllMarkers();

    m_lastMapSaveDirectory = loadedData.mapDirectory;
    updateWindowTitle();
    selectZone(0);
    m_subZoneDrawer->refresh();

    if (unresolvedTileCount > 0) {
        MessageDialog::inform(
                this, "Mapa cargado parcialmente",
                QString("El mapa \"%1\" se cargó, pero %2 tiles no pudieron resolverse.")
                        .arg(m_document.name())
                        .arg(unresolvedTileCount));
    }

    return true;
}

void MainWindow::initializeZone(ZoneType type, bool createDefaultSubZone) {
    int index = m_zones.size();
    QPushButton* button = zoneButton(type);
    m_zones.append({type, button, {}});
    connect(button, &QPushButton::clicked, this, [this, index]() {
        if (!ensureTriggerPlacementInactive()) {
            return;
        }
        selectZone(index);
        m_subZoneDrawer->hide();
    });
    if (createDefaultSubZone) {
        createSubZone(index, EditorConfig::DEFAULT_SUBZONE_SIZE, false);
    }
}

QPushButton* MainWindow::zoneButton(ZoneType type) const {
    switch (type) {
        case ZoneType::Farm:
            return ui->zoneFarmButton;
        case ZoneType::House:
            return ui->zoneHouseButton;
        case ZoneType::Village:
            return ui->zoneVillageButton;
        case ZoneType::Dungeon:
            return ui->zoneDungeonButton;
        case ZoneType::CommunityCenter:
            return ui->zoneCommunityCenterButton;
    }
    return nullptr;
}

void MainWindow::selectZone(int index) {
    if (index < 0 || index >= m_zones.size()) {
        return;
    }

    // A zone without subzones has nothing to show
    const std::vector<std::unique_ptr<SubZone>>& subZones = documentZone(index).subZones();
    if (subZones.empty()) {
        return;
    }
    selectSubZone(index, subZones.front()->id());
}

void MainWindow::createSubZone(int zoneIndex, QSize size, bool activate) {
    if (zoneIndex < 0 || zoneIndex >= m_zones.size()) {
        return;
    }

    SubZone& subZone = documentZone(zoneIndex).addSubZone(size);
    const int id = subZone.id();
    attachScene(zoneIndex, id, new MapScene(subZone, m_assets, *m_brushState, this));

    m_subZoneDrawer->refresh();
    if (activate) {
        selectSubZone(zoneIndex, id);
    }
}

void MainWindow::askAndCreateSubZone(int zoneIndex) {
    if (zoneIndex < 0 || !ensureTriggerPlacementInactive()) {
        return;
    }

    const std::optional<QSize> size = SubZoneSizeDialog::ask(
            this,
            QString("Nueva subzona de %1").arg(zoneInfo(m_zones.at(zoneIndex).type).displayName),
            EditorConfig::DEFAULT_SUBZONE_SIZE);
    if (size) {
        createSubZone(zoneIndex, *size);
    }
}

void MainWindow::askAndResizeSubZone(int zoneIndex, int subZoneId) {
    MapScene* scene = sceneFor(zoneIndex, subZoneId);
    if (!scene || !ensureTriggerPlacementInactive()) {
        return;
    }

    const QSize currentSize = scene->subZone().size();
    const std::optional<QSize> size = SubZoneSizeDialog::ask(
            this, QString("Dimensiones de %1").arg(subZoneLabel(zoneIndex, subZoneId)),
            currentSize);
    if (!size || *size == currentSize) {
        return;
    }

    // Anything left outside is lost so, ask for confirmation
    if (size->width() < currentSize.width() || size->height() < currentSize.height()) {
        if (!MessageDialog::confirm(this, "Achicar subzona",
                                    "Se perderá lo que quede fuera del nuevo tamaño (tiles, "
                                    "prefabs y triggers). Esta acción no se puede deshacer.")) {
            return;
        }
    }

    m_document.resizeSubZone(m_zones.at(zoneIndex).type, subZoneId, *size);
    scene->applySubZoneSize();
    // Markers of the triggers left outside go away
    m_triggerManager->rebuildAllMarkers();
    if (scene == m_mapScene) {
        ui->mapView->centerOnMap();
    }
}

void MainWindow::askAndDeleteSubZone(int zoneIndex, int subZoneId) {
    MapScene* scene = sceneFor(zoneIndex, subZoneId);
    if (!scene || !ensureTriggerPlacementInactive()) {
        return;
    }

    const QString question = QString("¿Eliminar %1 y sus triggers? Esta acción no se puede "
                                     "deshacer.")
                                     .arg(subZoneLabel(zoneIndex, subZoneId));
    if (!MessageDialog::confirm(this, "Eliminar subzona", question)) {
        return;
    }

    QHash<int, MapScene*>& scenes = m_zones[zoneIndex].scenes;
    scenes.remove(subZoneId);
    if (scene == m_mapScene) {
        ui->mapView->setScene(nullptr);
        m_mapScene = nullptr;
    }
    m_triggerManager->unregisterScene(scene);
    delete scene;

    m_document.removeSubZone(m_zones.at(zoneIndex).type, subZoneId);

    // Key every scene by the new id of its subzone
    QHash<int, MapScene*> renumberedScenes;
    for (MapScene* remainingScene: scenes) {
        renumberedScenes.insert(remainingScene->subZone().id(), remainingScene);
    }
    scenes = renumberedScenes;

    // Markers of removed triggers go away, and the labels of the moved ones are updated
    m_triggerManager->rebuildAllMarkers();
    selectSubZoneAfterDeletion(zoneIndex, subZoneId);
    m_subZoneDrawer->refresh();
}

void MainWindow::selectSubZoneAfterDeletion(int zoneIndex, int deletedSubZoneId) {
    if (m_activeZoneIndex != zoneIndex) {
        return;
    }

    if (deletedSubZoneId < m_activeSubZoneId) {
        selectSubZone(zoneIndex, m_activeSubZoneId - 1);
        return;
    }
    if (deletedSubZoneId > m_activeSubZoneId) {
        return;
    }

    // The active one was deleted
    const int subZoneCount = static_cast<int>(documentZone(zoneIndex).subZones().size());
    if (subZoneCount > 0) {
        selectSubZone(zoneIndex, qMin(deletedSubZoneId, subZoneCount - 1));
        return;
    }

    // The zone is empty now: the first zone that still has subzones
    // TODO: Don't allow empty zones?
    for (int index = 0; index < m_zones.size(); ++index) {
        if (!documentZone(index).subZones().empty()) {
            selectZone(index);
            return;
        }
    }
    clearActiveSubZone();
}

void MainWindow::clearActiveSubZone() {
    const ZoneType previousZone = m_zones.at(m_activeZoneIndex).type;
    m_activeZoneIndex = -1;
    m_activeSubZoneId = -1;
    m_mapScene = nullptr;
    ui->mapView->setScene(nullptr);
    for (ZoneView& zone: m_zones) {
        zone.button->setChecked(false);
    }
    m_subZoneDrawer->setActiveSubZone(previousZone, -1);
    ui->currentSubZoneLabel->setText("Sin subzonas");
}

void MainWindow::attachScene(int zoneIndex, int subZoneId, MapScene* scene) {
    // Escape in a tile layer drops the brush: no preview and nothing selected in the browser
    connect(scene, &MapScene::brushClearRequested, this, [this]() {
        m_brushState->setBrush(Brush::none());
        m_assetBrowser->clearSelection();
    });
    m_triggerManager->registerScene(scene);
    m_zones[zoneIndex].scenes.insert(subZoneId, scene);
}

int MainWindow::zoneIndexOf(ZoneType type) const {
    for (int zoneIndex = 0; zoneIndex < m_zones.size(); ++zoneIndex) {
        if (m_zones.at(zoneIndex).type == type) {
            return zoneIndex;
        }
    }
    return -1;
}

Zone& MainWindow::documentZone(int zoneIndex) {
    return m_document.zone(m_zones.at(zoneIndex).type);
}

const Zone& MainWindow::documentZone(int zoneIndex) const {
    return m_document.zone(m_zones.at(zoneIndex).type);
}

MapScene* MainWindow::sceneFor(int zoneIndex, int subZoneId) const {
    if (zoneIndex < 0 || zoneIndex >= m_zones.size()) {
        return nullptr;
    }
    return m_zones.at(zoneIndex).scenes.value(subZoneId, nullptr);
}

void MainWindow::selectSubZone(int zoneIndex, int subZoneId) {
    if (zoneIndex < 0 || zoneIndex >= m_zones.size()) {
        return;
    }

    MapScene* scene = sceneFor(zoneIndex, subZoneId);
    if (!scene) {
        return;
    }

    m_activeZoneIndex = zoneIndex;
    m_activeSubZoneId = subZoneId;
    m_mapScene = scene;
    ui->mapView->setScene(m_mapScene);
    m_mapScene->setCurrentLayer(ui->layerComboBox->currentIndex());
    m_mapScene->setCollisionsVisible(ui->collisionsButton->isChecked());

    // Update the checked state of the zones buttons
    for (int i = 0; i < m_zones.size(); ++i) {
        m_zones[i].button->setChecked(i == zoneIndex);
    }

    m_subZoneDrawer->setActiveSubZone(m_zones.at(zoneIndex).type, subZoneId);

    ui->currentSubZoneLabel->setText(subZoneLabel(zoneIndex, subZoneId));
}

bool MainWindow::ensureTriggerPlacementInactive() {
    if (!m_triggerManager->isPlacementActive()) {
        return true;
    }

    MessageDialog::inform(this, "Trigger en curso",
                          "Cancela o termina el trigger actual antes de continuar.");
    return false;
}

QString MainWindow::subZoneLabel(int zoneIndex, int subZoneId) const {
    return subZoneDisplayName(m_zones.at(zoneIndex).type, subZoneId);
}

void MainWindow::startTriggerPlacement(int targetZoneIndex, int targetSubZoneId) {
    // A trigger leads to another subzone, and it needs an active subzone to start from (the
    // trigger manager checks that both subzones exist)
    if (m_activeZoneIndex < 0 ||
        (m_activeZoneIndex == targetZoneIndex && m_activeSubZoneId == targetSubZoneId)) {
        return;
    }

    m_subZoneDrawer->hide();
    m_triggerManager->startPlacement(m_zones.at(m_activeZoneIndex).type, m_activeSubZoneId,
                                     m_zones.at(targetZoneIndex).type, targetSubZoneId);
}
