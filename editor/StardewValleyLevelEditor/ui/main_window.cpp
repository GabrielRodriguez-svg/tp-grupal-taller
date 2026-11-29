#include "ui/main_window.h"

#include <QCursor>
#include <QDir>
#include <QFileDialog>
#include <QFrame>
#include <QHBoxLayout>
#include <QJsonObject>
#include <QLayoutItem>
#include <QMap>
#include <QMessageBox>
#include <QMouseEvent>
#include <QPair>
#include <QPixmap>
#include <QPushButton>
#include <QScrollBar>
#include <QSet>
#include <QTimer>
#include <QVBoxLayout>
#include <QWheelEvent>
#include <algorithm>
#include <optional>

#include "core/editor_config.h"
#include "scene/asset_browser_scene.h"
#include "scene/map_scene.h"
#include "tools/trigger_manager.h"
#include "ui/main_menu.h"

#include "ui_main_window.h"

MainWindow::MainWindow(const QString& mapName, bool createDefaultSubZones, QWidget* parent):
        QMainWindow(parent),
        ui(new Ui::MainWindow),
        m_mapScene(nullptr),
        m_assetBrowserScene(nullptr),
        m_triggerManager(nullptr),
        m_activeZoneIndex(-1),
        m_activeSubZoneId(-1),
        m_subZoneDrawerZoneIndex(-1),
        m_isSubZoneDrawerOpen(false),
        m_subZoneDrawerAnimation(nullptr),
        m_subZoneDrawerCloseTimer(nullptr),
        m_mapName(mapName.trimmed().isEmpty() ? QString("Nuevo mapa") : mapName.trimmed()),
        m_lastMapSaveDirectory(),
        m_isAssetBrowserOpen(false),
        m_currentAssetCategory(),
        m_hasCenteredMapView(false),
        m_mapZoomPercent(qRound(EditorConfig::UI_ZOOM * 100)),
        m_pendingWheelZoomDelta(0),
        m_isMapPanning(false),
        m_lastMapPanPosition() {

    ui->setupUi(this);

    m_triggerManager = new TriggerManager(this);

    configureSubZoneDrawer();
    configureMapView();
    configureAssetBrowser();
    for (const ZoneInfo& info: ALL_ZONES) {
        initializeZone(info.type, createDefaultSubZones);
    }
    if (createDefaultSubZones) {
        selectZone(0);  // Select the first zone (Farm) by default
    }

    m_isAssetBrowserOpen = false;
    m_currentAssetCategory.clear();

    connectUiSignals();
    setTilesetZoom(ui->tilesetZoomSlider->value());
    setMapZoom(m_mapZoomPercent, ui->mapView->viewport()->rect().center());
    updateWindowTitle();
}
MainWindow::~MainWindow() { delete ui; }

void MainWindow::configureMapView() {
    ui->mapView->setAlignment(Qt::AlignCenter);  // Allign the scene in the center of the view
    ui->mapView->setTransformationAnchor(
            QGraphicsView::NoAnchor);  // Prevent the view from automatically adjusting the scene
                                       // when zooming
    ui->mapView->setResizeAnchor(
            QGraphicsView::AnchorViewCenter);  // Keep the scene centered when resizing the view
    ui->mapView->setMouseTracking(true);  // Enable mouse tracking to receive mouse move events even
                                          // when no buttons are pressed
    ui->mapView->viewport()->installEventFilter(
            this);  // Install an event filter to capture mouse events on the viewport
    ui->mapView->viewport()->setMouseTracking(
            true);  // Enable mouse tracking on the viewport to receive mouse move events even when
                    // no buttons are pressed
}

void MainWindow::configureSubZoneDrawer() {
    ui->subZoneDrawerWidget->hide();
    ui->subZoneDrawerWidget->setFixedWidth(210);
    m_subZoneDrawerAnimation = new QPropertyAnimation(ui->subZoneDrawerWidget, "geometry", this);
    m_subZoneDrawerAnimation->setDuration(180);
    m_subZoneDrawerAnimation->setEasingCurve(QEasingCurve::OutCubic);
    connect(m_subZoneDrawerAnimation, &QPropertyAnimation::finished, this, [this]() {
        if (!m_isSubZoneDrawerOpen) {
            ui->subZoneDrawerWidget->hide();
        }
    });

    m_subZoneDrawerCloseTimer = new QTimer(this);
    m_subZoneDrawerCloseTimer->setSingleShot(true);
    m_subZoneDrawerCloseTimer->setInterval(160);
    connect(m_subZoneDrawerCloseTimer, &QTimer::timeout, this,
            &MainWindow::hideSubZoneDrawerIfPointerOutside);
    ui->subZoneDrawerWidget->installEventFilter(this);
    ui->subZonesSelectionButtonsWidget->installEventFilter(this);
    ui->addSubZoneButton->installEventFilter(this);
}

void MainWindow::configureAssetBrowser() {
    ui->assetCategoryFrame->setMinimumWidth(360);

    QString errorMessage;
    if (!AssetCatalog::loadDefault(m_assetCatalog, errorMessage)) {
        QMessageBox::critical(this, "Asset catalog error", errorMessage);
    }

    m_assetBrowserScene = new AssetBrowserScene(this);

    configureTilesetView();
}


void MainWindow::configureTilesetView() {
    ui->tilesetView->setScene(m_assetBrowserScene);
    ui->tilesetView->setAlignment(
            Qt::AlignLeft | Qt::AlignTop);  // Align the scene to the top-left corner of the view
    ui->tilesetView->setTransformationAnchor(
            QGraphicsView::NoAnchor);  // Prevent the view from automatically adjusting the scene
                                       // when zooming
    ui->tilesetView->setResizeAnchor(
            QGraphicsView::NoAnchor);  // Keep the scene aligned to the top-left corner when
                                       // resizing the view
    ui->tilesetView->setFrameShape(
            QFrame::NoFrame);  // Remove the frame around the view for a cleaner look
    ui->tilesetView->setDragMode(
            QGraphicsView::NoDrag);  // Disable dragging of the view to prevent accidental movement
                                     // of the tileset scene
    ui->tilesetView->setHorizontalScrollBarPolicy(
            Qt::ScrollBarAsNeeded);  // Show horizontal scroll bar only when necessary
    ui->tilesetView->setVerticalScrollBarPolicy(
            Qt::ScrollBarAsNeeded);  // Show vertical scroll bar only when necessary

    m_isAssetBrowserOpen = false;
    m_currentAssetCategory = "";
}

void MainWindow::connectUiSignals() {
    connect(ui->tilesetZoomSlider, &QSlider::valueChanged, this, &MainWindow::setTilesetZoom);
    connect(ui->layerComboBox, &QComboBox::currentIndexChanged, this,
            &MainWindow::handleLayerChanged);
    connect(ui->btn25PercentMapViewZoom, &QPushButton::clicked, this,
            [this]() { setMapZoomPreset(25); });
    connect(ui->btn50PercentMapViewZoom, &QPushButton::clicked, this,
            [this]() { setMapZoomPreset(50); });
    connect(ui->btn100PercentMapViewZoom, &QPushButton::clicked, this,
            [this]() { setMapZoomPreset(100); });
    connect(ui->btn150PercentMapViewZoom, &QPushButton::clicked, this,
            [this]() { setMapZoomPreset(150); });
    connect(ui->btn200PercentMapViewZoom, &QPushButton::clicked, this,
            [this]() { setMapZoomPreset(200); });
    connect(ui->btnMapViewZoomIn, &QPushButton::clicked, this, &MainWindow::zoomMapIn);
    connect(ui->btnMapViewZoomOut, &QPushButton::clicked, this, &MainWindow::zoomMapOut);
    connect(ui->saveButton, &QPushButton::clicked, this, &MainWindow::saveMap);
    connect(ui->exitButton, &QPushButton::clicked, this, &MainWindow::returnToMainMenu);
    connect(ui->addSubZoneButton, &QPushButton::clicked, this, [this]() {
        if (!ensureTriggerPlacementInactive()) {
            return;
        }
        if (m_subZoneDrawerZoneIndex >= 0) {
            createSubZone(m_subZoneDrawerZoneIndex);
        }
    });
    connect(m_triggerManager, &TriggerManager::layerChangeRequested, ui->layerComboBox,
            &QComboBox::setCurrentIndex);
    connect(m_triggerManager, &TriggerManager::subZoneChangeRequested, this,
            &MainWindow::selectSubZone);
    connect(m_triggerManager, &TriggerManager::errorOccurred, this,
            [this](const QString& message) { QMessageBox::warning(this, "Trigger", message); });
    setTilesetZoom(ui->tilesetZoomSlider->value());
    setMapZoom(m_mapZoomPercent, ui->mapView->viewport()->rect().center());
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

    ui->topBarWidget->setGeometry(0, 0, width() - rightScrollBarWidth, ui->topBarWidget->height());

    int stripY = ui->topBarWidget->height();
    int drawerHeight = height() - stripY - bottomScrollBarHeight;

    int drawerWidth = ui->assetCategoryFrame->width() + ui->categoryButtonsWidget->width();
    ui->assetBrowserDrawer->resize(drawerWidth, drawerHeight);
    int targetX = m_isAssetBrowserOpen ? 0 : -ui->assetCategoryFrame->width();
    ui->assetBrowserDrawer->move(targetX, stripY);

    ui->layersWidget->setGeometry(width() - ui->layersWidget->width() - rightScrollBarWidth, stripY,
                                  ui->layersWidget->width(), ui->layersWidget->height());

    int allZoneButtonsLength = ui->zoneFarmButton->width() + ui->zoneHouseButton->width() +
                               ui->zoneVillageButton->width() + ui->zoneDungeonButton->width() +
                               ui->zoneCommunityCenterButton->width();
    int zoneBarWidth = qMin(allZoneButtonsLength + 50, width() - 20);
    ui->zoneSelectorWidget->setGeometry(
            (width() - zoneBarWidth) / 2,
            height() - bottomScrollBarHeight - ui->zoneSelectorWidget->height() - 12, zoneBarWidth,
            ui->zoneSelectorWidget->height());

    if (m_isSubZoneDrawerOpen) {
        m_subZoneDrawerAnimation->stop();
        ui->subZoneDrawerWidget->setGeometry(subZoneDrawerGeometry(m_subZoneDrawerZoneIndex));
    }

    ui->currentSubZoneLabel->setGeometry(
            width() / 2 - ui->currentSubZoneLabel->width() / 2, ui->topBarWidget->height() - 10,
            ui->currentSubZoneLabel->width(), ui->currentSubZoneLabel->height());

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
        ui->mapView->centerOn(EditorConfig::MAP_WIDTH * EditorConfig::TILE_SIZE / 2.0,
                              EditorConfig::MAP_HEIGHT * EditorConfig::TILE_SIZE / 2.0);
        m_hasCenteredMapView = true;
    }

    if (!m_isAssetBrowserOpen) {
        int targetX = -ui->assetCategoryFrame->width();
        ui->assetBrowserDrawer->move(targetX, ui->topBarWidget->height());
    }
}

void MainWindow::updateWindowTitle() {
    setWindowTitle(QString("Editor de Niveles - %1").arg(m_mapName));
}

void MainWindow::returnToMainMenu() {
    if (!ensureTriggerPlacementInactive()) {
        return;
    }

    const QMessageBox::StandardButton answer =
            QMessageBox::question(this, "Volver al menú principal",
                                  "¿Deseas volver al menú principal? Los cambios no guardados se "
                                  "perderán.",
                                  QMessageBox::Yes | QMessageBox::No, QMessageBox::No);
    if (answer != QMessageBox::Yes) {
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

    const QString initialDirectory =
            m_lastMapSaveDirectory.isEmpty() ? QDir::currentPath() : m_lastMapSaveDirectory;
    const QString outputDirectory = QFileDialog::getExistingDirectory(
            this, "Seleccionar carpeta para guardar el mapa", initialDirectory,
            QFileDialog::ShowDirsOnly | QFileDialog::DontResolveSymlinks);
    if (outputDirectory.isEmpty()) {
        return;
    }

    QVector<ZoneType> zoneTypes;
    QVector<QVector<QPair<int, MapScene*>>> zoneSubZones;
    zoneTypes.reserve(m_zones.size());
    zoneSubZones.reserve(m_zones.size());
    for (const Zone& zone: m_zones) {
        zoneTypes.append(zone.type);
        QVector<QPair<int, MapScene*>> subZones;
        subZones.reserve(zone.subZones.size());
        for (const SubZone& subZone: zone.subZones) {
            subZones.append({subZone.id, subZone.scene});
        }
        zoneSubZones.append(subZones);
    }

    QString errorMessage;
    if (!MapSerializer::saveMap(outputDirectory, m_mapName, zoneTypes, zoneSubZones,
                                m_triggerManager, errorMessage)) {
        QMessageBox::critical(this, "Error",
                              QString("No se pudo guardar el mapa: %1").arg(errorMessage));
        return;
    }

    m_lastMapSaveDirectory = outputDirectory;
    QMessageBox::information(this, "Éxito",
                             QString("El mapa \"%1\" se guardó correctamente.").arg(m_mapName));
}

bool MainWindow::loadMapFromFile(const QString& mapFilePath, QString& errorMessage) {
    LoadedMapData loadedData;
    if (!MapSerializer::loadMap(mapFilePath, m_assetCatalog, this, loadedData, errorMessage)) {
        return false;
    }

    for (const LoadedZoneData& loadedZone: loadedData.zones) {
        int zoneIndex = -1;
        for (int i = 0; i < m_zones.size(); ++i) {
            if (m_zones.at(i).type == loadedZone.type) {
                zoneIndex = i;
                break;
            }
        }
        if (zoneIndex < 0) {
            continue;
        }

        Zone& zone = m_zones[zoneIndex];
        for (const LoadedSubZoneData& loadedSubZone: loadedZone.subZones) {
            zone.subZones.append({loadedSubZone.id, loadedSubZone.scene});
            connect(m_assetBrowserScene, &AssetBrowserScene::tileSelected, loadedSubZone.scene,
                    &MapScene::setCurrentBrush);
            connect(m_assetBrowserScene, &AssetBrowserScene::prefabSelected, loadedSubZone.scene,
                    &MapScene::setCurrentPrefabBrush);
            m_triggerManager->registerScene(loadedSubZone.scene);
        }
    }

    restoreTriggersFromLoadedMap(loadedData);

    m_mapName = loadedData.mapName;
    m_lastMapSaveDirectory = loadedData.mapDirectory;
    updateWindowTitle();
    selectZone(0);
    if (m_subZoneDrawerZoneIndex >= 0) {
        populateSubZoneButtons(m_subZoneDrawerZoneIndex);
    }

    if (loadedData.unresolvedTileCount > 0) {
        QMessageBox::warning(
                this, "Mapa cargado parcialmente",
                QString("El mapa \"%1\" se cargó, pero %2 tiles no pudieron resolverse.")
                        .arg(m_mapName)
                        .arg(loadedData.unresolvedTileCount));
    }

    return true;
}

void MainWindow::restoreTriggersFromLoadedMap(const LoadedMapData& loadedData) {
    struct TriggerGroupKey {
        int targetType = -1;
        int targetSubZone = -1;
        int offsetX = 0;
        int offsetY = 0;

        bool operator<(const TriggerGroupKey& other) const {
            if (targetType != other.targetType) {
                return targetType < other.targetType;
            }
            if (targetSubZone != other.targetSubZone) {
                return targetSubZone < other.targetSubZone;
            }
            if (offsetX != other.offsetX) {
                return offsetX < other.offsetX;
            }
            return offsetY < other.offsetY;
        }
    };

    auto findEndpoint = [this](ZoneType zoneType, int subZoneId, TriggerEndpoint& outEndpoint) {
        for (int zoneIndex = 0; zoneIndex < m_zones.size(); ++zoneIndex) {
            const Zone& zone = m_zones.at(zoneIndex);
            if (zone.type != zoneType) {
                continue;
            }
            const int subIndex = subZoneId - 1;
            if (subIndex < 0 || subIndex >= zone.subZones.size()) {
                return false;
            }
            outEndpoint = {zone.subZones.at(subIndex).scene, zoneIndex, zone.type, subZoneId,
                           subZoneLabel(zoneIndex, subZoneId)};
            return true;
        }
        return false;
    };

    for (const LoadedZoneData& loadedZone: loadedData.zones) {
        for (const LoadedSubZoneData& loadedSubZone: loadedZone.subZones) {
            TriggerEndpoint sourceEndpoint;
            if (!findEndpoint(loadedZone.type, loadedSubZone.id, sourceEndpoint)) {
                continue;
            }

            QMap<TriggerGroupKey, QSet<QPair<int, int>>> groupedTiles;
            for (const QJsonValue& triggerValue: loadedSubZone.triggers) {
                if (!triggerValue.isObject()) {
                    continue;
                }
                const QJsonObject triggerObject = triggerValue.toObject();
                const QJsonObject toObject = triggerObject.value("to").toObject();
                const int srcX = triggerObject.value("x").toInt(-1);
                const int srcY = triggerObject.value("y").toInt(-1);
                const int dstType = toObject.value("type").toInt(-1);
                const int dstSubZone = toObject.value("subzone").toInt(-1);
                const int dstX = toObject.value("x").toInt(-1);
                const int dstY = toObject.value("y").toInt(-1);
                if (srcX < 0 || srcY < 0 || dstX < 0 || dstY < 0) {
                    continue;
                }

                TriggerGroupKey key{dstType, dstSubZone, dstX - srcX, dstY - srcY};
                groupedTiles[key].insert({srcX, srcY});
            }

            for (auto it = groupedTiles.begin(); it != groupedTiles.end(); ++it) {
                TriggerEndpoint targetEndpoint;
                const std::optional<ZoneType> targetType = zoneTypeFromInt(it.key().targetType);
                if (!targetType ||
                    !findEndpoint(*targetType, it.key().targetSubZone, targetEndpoint)) {
                    continue;
                }

                QSet<QPair<int, int>> remaining = it.value();
                while (!remaining.isEmpty()) {
                    QList<QPair<int, int>> sorted = remaining.values();
                    std::sort(sorted.begin(), sorted.end(),
                              [](const QPair<int, int>& a, const QPair<int, int>& b) {
                                  if (a.second != b.second) {
                                      return a.second < b.second;
                                  }
                                  return a.first < b.first;
                              });

                    const int startX = sorted.first().first;
                    const int startY = sorted.first().second;
                    int rectWidth = 1;
                    while (remaining.contains({startX + rectWidth, startY})) {
                        ++rectWidth;
                    }

                    int rectHeight = 1;
                    bool canExpandDown = true;
                    while (canExpandDown) {
                        for (int dx = 0; dx < rectWidth; ++dx) {
                            if (!remaining.contains({startX + dx, startY + rectHeight})) {
                                canExpandDown = false;
                                break;
                            }
                        }
                        if (canExpandDown) {
                            ++rectHeight;
                        }
                    }

                    for (int dy = 0; dy < rectHeight; ++dy) {
                        for (int dx = 0; dx < rectWidth; ++dx) {
                            remaining.remove({startX + dx, startY + dy});
                        }
                    }

                    const QRect sourceArea(startX, startY, rectWidth, rectHeight);
                    const QRect destinationArea(startX + it.key().offsetX,
                                                startY + it.key().offsetY, rectWidth, rectHeight);
                    m_triggerManager->addLoadedConnection(sourceEndpoint, targetEndpoint,
                                                          sourceArea, destinationArea);
                }
            }
        }
    }
}

void MainWindow::initializeZone(ZoneType type, bool createDefaultSubZone) {
    int index = m_zones.size();
    QPushButton* button = zoneButton(type);
    m_zones.append({type, button, {}});
    button->installEventFilter(this);
    connect(button, &QPushButton::clicked, this, [this, index]() {
        if (!ensureTriggerPlacementInactive()) {
            return;
        }
        selectZone(index);
        hideSubZoneDrawer();
    });
    if (createDefaultSubZone) {
        createSubZone(index, false);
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

    selectSubZone(index, m_zones[index].subZones.first().id);
}

void MainWindow::createSubZone(int zoneIndex, bool activate) {
    if (zoneIndex < 0 || zoneIndex >= m_zones.size()) {
        return;
    }

    Zone& zone = m_zones[zoneIndex];
    int id = zone.subZones.isEmpty() ? 1 : zone.subZones.last().id + 1;
    MapScene* scene = new MapScene(id, this);
    connect(m_assetBrowserScene, &AssetBrowserScene::tileSelected, scene,
            &MapScene::setCurrentBrush);
    connect(m_assetBrowserScene, &AssetBrowserScene::prefabSelected, scene,
            &MapScene::setCurrentPrefabBrush);
    m_triggerManager->registerScene(scene);
    zone.subZones.append({id, scene});


    if (m_subZoneDrawerZoneIndex == zoneIndex) {
        populateSubZoneButtons(zoneIndex);
    }
    if (activate) {
        selectSubZone(zoneIndex, id);
    }
}

void MainWindow::selectSubZone(int zoneIndex, int subZoneId) {
    if (zoneIndex < 0 || zoneIndex >= m_zones.size()) {
        return;
    }

    const Zone& zone = m_zones[zoneIndex];
    int subZoneIndex = subZoneId - 1;
    if (subZoneIndex < 0 || subZoneIndex >= zone.subZones.size()) {
        return;
    }

    const SubZone& subZone = zone.subZones.at(subZoneIndex);
    m_activeZoneIndex = zoneIndex;
    m_activeSubZoneId = subZoneId;
    m_mapScene = subZone.scene;
    ui->mapView->setScene(m_mapScene);
    m_mapScene->setCurrentLayer(ui->layerComboBox->currentIndex());

    // Update the checked state of the zones buttons
    for (int i = 0; i < m_zones.size(); ++i) {
        m_zones[i].button->setChecked(i == zoneIndex);
    }

    if (m_subZoneDrawerZoneIndex >= 0) {
        const QList<QPushButton*> buttons =
                ui->subZonesSelectionButtonsWidget->findChildren<QPushButton*>();
        for (QPushButton* button: buttons) {
            if (button->property("subZoneSelectButton").toBool()) {
                button->setChecked(button->property("subZoneId").toInt() == subZoneId &&
                                   m_subZoneDrawerZoneIndex == zoneIndex);
            }
        }
    }

    ui->currentSubZoneLabel->setText(subZoneLabel(zoneIndex, subZoneId));
}

void MainWindow::populateSubZoneButtons(int zoneIndex) {
    if (zoneIndex < 0 || zoneIndex >= m_zones.size()) {
        return;
    }

    const Zone& zone = m_zones[zoneIndex];
    QVBoxLayout* layout = qobject_cast<QVBoxLayout*>(ui->subZonesSelectionButtonsWidget->layout());
    while (QLayoutItem* item = layout->takeAt(0)) {
        delete item->widget();
        delete item;
    }

    int subZoneRowHeight = 64;
    for (int i = zone.subZones.size() - 1; i >= 0; --i) {
        const SubZone& subZone = zone.subZones.at(i);
        QWidget* row = new QWidget(ui->subZonesSelectionButtonsWidget);
        QHBoxLayout* rowLayout = new QHBoxLayout(row);
        rowLayout->setContentsMargins(0, 0, 0, 0);
        rowLayout->setSpacing(4);

        // SubZone select button
        QPushButton* button = new QPushButton(QString("Subzona %1").arg(subZone.id), row);

        button->setCheckable(true);
        button->setFixedHeight(subZoneRowHeight);

        button->setProperty("subZoneId", subZone.id);
        button->setProperty("subZoneSelectButton", true);
        button->setProperty("class", "HomesteadButton");

        button->setStyleSheet("font-size: 10pt;");

        button->setChecked(zoneIndex == m_activeZoneIndex && subZone.id == m_activeSubZoneId);
        button->installEventFilter(this);

        connect(button, &QPushButton::clicked, this, [this, zoneIndex, id = subZone.id]() {
            if (!ensureTriggerPlacementInactive()) {
                return;
            }
            selectSubZone(zoneIndex, id);
            hideSubZoneDrawer();
        });
        rowLayout->addWidget(button, 1);

        // Vertical layout holding Trigger add button, Modify Dimensions button and Delete subzone
        // button
        QHBoxLayout* subZoneButtonsLayout = new QHBoxLayout();
        subZoneButtonsLayout->setSpacing(4);
        subZoneButtonsLayout->setContentsMargins(0, 0, 0, 0);
        // Layout vertical para Trigger y Dimensions
        QVBoxLayout* leftButtonsLayout = new QVBoxLayout();
        leftButtonsLayout->setSpacing(4);
        leftButtonsLayout->setContentsMargins(0, 0, 0, 0);
        leftButtonsLayout->setAlignment(Qt::AlignCenter);


        // Trigger add button
        QPushButton* triggerButton = new QPushButton(row);
        triggerButton->setFixedSize(30, 30);
        triggerButton->setProperty("subZoneId", subZone.id);
        triggerButton->setProperty("class", "EntryTriggerButton");
        triggerButton->setToolTip(QString("Crear trigger desde la subzona activa hacia %1")
                                          .arg(subZoneLabel(zoneIndex, subZone.id)));
        triggerButton->setAccessibleName(triggerButton->toolTip());
        triggerButton->installEventFilter(this);

        connect(triggerButton, &QPushButton::clicked, this,
                [this, zoneIndex, id = subZone.id]() { startTriggerPlacement(zoneIndex, id); });
        leftButtonsLayout->addWidget(triggerButton);

        // Modify dimmensions button
        QPushButton* dimensionsButton = new QPushButton(row);
        dimensionsButton->setFixedSize(30, 30);
        dimensionsButton->setProperty("subZoneId", subZone.id);
        dimensionsButton->setProperty("class", "DimensionsButton");
        dimensionsButton->setToolTip(
                QString("Modificar dimensiones de %1").arg(subZoneLabel(zoneIndex, subZone.id)));
        dimensionsButton->setAccessibleName(dimensionsButton->toolTip());
        dimensionsButton->installEventFilter(this);
        // connect(dimensionsButton, &QPushButton::clicked, this, [this, zoneIndex, id =
        // subZone.id]() { showDimensionsDialog(zoneIndex, id); });
        leftButtonsLayout->addWidget(dimensionsButton);

        subZoneButtonsLayout->addLayout(leftButtonsLayout);

        // Delete button
        QPushButton* deleteSubZoneButton = new QPushButton(row);
        deleteSubZoneButton->setFixedHeight(64);
        deleteSubZoneButton->setSizePolicy(QSizePolicy::Fixed, QSizePolicy::Expanding);
        deleteSubZoneButton->setProperty("subZoneId", subZone.id);
        deleteSubZoneButton->setProperty("class", "DeleteButton");
        deleteSubZoneButton->setToolTip(
                QString("Eliminar %1").arg(subZoneLabel(zoneIndex, subZone.id)));
        deleteSubZoneButton->setAccessibleName(deleteSubZoneButton->toolTip());
        deleteSubZoneButton->installEventFilter(this);
        // connect(deleteSubZoneButton, &QPushButton::clicked, this, [this, zoneIndex, id =
        // subZone.id]() { showDeleteSubZoneConfirmation(zoneIndex, id); });
        subZoneButtonsLayout->addWidget(deleteSubZoneButton);

        rowLayout->addLayout(subZoneButtonsLayout);

        row->installEventFilter(this);
        layout->addWidget(row);
    }

    int calculatedHeight = (zone.subZones.size() + 1) * subZoneRowHeight +
                           zone.subZones.size() * layout->spacing() +
                           ui->subZoneDrawerLayout->contentsMargins().top() +
                           ui->subZoneDrawerLayout->contentsMargins().bottom() +
                           ui->subZoneDrawerLayout->spacing();

    ui->subZoneDrawerWidget->setFixedHeight(
            calculatedHeight > this->height() / 2 ? this->height() / 2 : calculatedHeight);
    if (m_isSubZoneDrawerOpen && m_subZoneDrawerZoneIndex == zoneIndex) {
        ui->subZoneDrawerWidget->setGeometry(subZoneDrawerGeometry(zoneIndex));
    }
}

bool MainWindow::ensureTriggerPlacementInactive() {
    if (!m_triggerManager->isPlacementActive()) {
        return true;
    }

    QMessageBox::warning(this, "Trigger en curso",
                         "Cancela o termina el trigger actual antes de continuar.");
    return false;
}

QString MainWindow::subZoneLabel(int zoneIndex, int subZoneId) const {
    return QString("%1 - Subzona %2")
            .arg(zoneInfo(m_zones.at(zoneIndex).type).displayName)
            .arg(subZoneId);
}

void MainWindow::startTriggerPlacement(int targetZoneIndex, int targetSubZoneId) {
    if (m_activeZoneIndex == targetZoneIndex && m_activeSubZoneId == targetSubZoneId) {
        return;
    }

    const Zone& sourceZone = m_zones.at(m_activeZoneIndex);
    int sourceIndex = m_activeSubZoneId - 1;
    const Zone& targetZone = m_zones.at(targetZoneIndex);
    int targetIndex = targetSubZoneId - 1;
    if (sourceIndex < 0 || sourceIndex >= sourceZone.subZones.size() || targetIndex < 0 ||
        targetIndex >= targetZone.subZones.size()) {
        return;
    }

    hideSubZoneDrawer();
    TriggerEndpoint source{m_mapScene, m_activeZoneIndex, sourceZone.type, m_activeSubZoneId,
                           subZoneLabel(m_activeZoneIndex, m_activeSubZoneId)};
    TriggerEndpoint target{targetZone.subZones.at(targetIndex).scene, targetZoneIndex,
                           targetZone.type, targetSubZoneId,
                           subZoneLabel(targetZoneIndex, targetSubZoneId)};

    m_triggerManager->startPlacement(source, target);
}

void MainWindow::showSubZoneDrawer(int zoneIndex) {
    if (zoneIndex < 0 || zoneIndex >= m_zones.size()) {
        return;
    }

    m_subZoneDrawerCloseTimer->stop();
    populateSubZoneButtons(zoneIndex);
    if (m_isSubZoneDrawerOpen && m_subZoneDrawerZoneIndex == zoneIndex) {
        return;
    }

    ui->subZoneDrawerWidget->setFixedWidth(m_zones[zoneIndex].button->width());

    m_subZoneDrawerZoneIndex = zoneIndex;
    QWidget* drawer = ui->subZoneDrawerWidget;
    QRect targetGeometry = subZoneDrawerGeometry(zoneIndex);
    QRect startGeometry =
            drawer->isVisible() ? drawer->geometry() : targetGeometry.translated(0, 18);

    m_isSubZoneDrawerOpen = true;
    m_subZoneDrawerAnimation->stop();
    drawer->setGeometry(startGeometry);
    drawer->show();
    drawer->raise();
    m_subZoneDrawerAnimation->setStartValue(startGeometry);
    m_subZoneDrawerAnimation->setEndValue(targetGeometry);
    m_subZoneDrawerAnimation->start();
}

void MainWindow::hideSubZoneDrawer() {
    m_subZoneDrawerCloseTimer->stop();
    if (!ui->subZoneDrawerWidget->isVisible()) {
        m_isSubZoneDrawerOpen = false;
        return;
    }

    m_isSubZoneDrawerOpen = false;
    QRect startGeometry = ui->subZoneDrawerWidget->geometry();
    m_subZoneDrawerAnimation->stop();
    m_subZoneDrawerAnimation->setStartValue(startGeometry);
    m_subZoneDrawerAnimation->setEndValue(startGeometry.translated(0, 18));
    m_subZoneDrawerAnimation->start();
}

void MainWindow::hideSubZoneDrawerIfPointerOutside() {
    if (!m_isSubZoneDrawerOpen) {
        return;
    }

    QPoint cursorPosition = QCursor::pos();
    QPoint drawerPosition = ui->subZoneDrawerWidget->mapFromGlobal(cursorPosition);
    if (ui->subZoneDrawerWidget->rect().contains(drawerPosition)) {
        return;
    }

    for (int i = 0; i < m_zones.size(); ++i) {
        QPushButton* button = m_zones[i].button;
        if (button->rect().contains(button->mapFromGlobal(cursorPosition))) {
            showSubZoneDrawer(i);
            return;
        }
    }

    hideSubZoneDrawer();
}

QRect MainWindow::subZoneDrawerGeometry(int zoneIndex) const {
    QWidget* parent = ui->centralwidget;
    const QPushButton* button = m_zones[zoneIndex].button;
    QPoint buttonTopLeft = button->mapTo(parent, QPoint(0, 0));
    QSize drawerSize = ui->subZoneDrawerWidget->size();

    int x = buttonTopLeft.x() + (button->width() - drawerSize.width()) / 2;
    x = qBound(0, x, qMax(0, parent->width() - drawerSize.width()));
    int y = qMax(0, buttonTopLeft.y() - drawerSize.height() + 4);
    return QRect(x, y, drawerSize.width(), drawerSize.height());
}

void MainWindow::animateAssetBrowser(int targetX, QEasingCurve::Type easing) {
    // Animation logic
    QPropertyAnimation* animation = new QPropertyAnimation(ui->assetBrowserDrawer, "pos");
    animation->setDuration(300);  // 300ms
    animation->setStartValue(ui->assetBrowserDrawer->pos());
    animation->setEndValue(QPoint(targetX, ui->assetBrowserDrawer->y()));
    animation->setEasingCurve(easing);
    animation->start(QAbstractAnimation::DeleteWhenStopped);
}

void MainWindow::openAssetBrowser() {
    if (m_isAssetBrowserOpen)
        return;

    animateAssetBrowser(0, QEasingCurve::OutCubic);
    m_isAssetBrowserOpen = true;
}
void MainWindow::closeAssetBrowser() {
    if (!m_isAssetBrowserOpen)
        return;

    animateAssetBrowser(-ui->assetCategoryFrame->width(), QEasingCurve::InCubic);
    m_isAssetBrowserOpen = false;
}


void MainWindow::displayCategoryTilesets(const QString& categoryName) {
    QList<AssetCatalog::TilesetRow> categoryRows = m_assetCatalog.value(categoryName);
    QList<QList<TilesetViewData>> viewRows;
    for (AssetCatalog::TilesetRow& categoryRow: categoryRows) {

        // Create a list of TilesetViewData for each row in the category
        QList<TilesetViewData> tilesets;
        for (TilesetDefinition& definition: categoryRow) {

            // Load the spritesheet image
            QPixmap spritesheet(definition.imagePath);
            if (spritesheet.isNull() || spritesheet.width() < EditorConfig::TILE_SIZE ||
                spritesheet.height() < EditorConfig::TILE_SIZE) {
                QMessageBox::warning(this, "Tileset no disponible",
                                     QString("No se pudo cargar una hoja de sprites válida: %1")
                                             .arg(definition.imagePath));
                continue;
            }

            // Validate prefab bounds
            QList<PrefabDefinition> validPrefabs;
            for (PrefabDefinition& prefab: definition.prefabs) {
                bool validBounds = prefab.sourceX >= 0 && prefab.sourceY >= 0 &&
                                   prefab.widthTiles > 0 && prefab.heightTiles > 0 &&
                                   prefab.sourceX + prefab.widthTiles <=
                                           spritesheet.width() / EditorConfig::TILE_SIZE &&
                                   prefab.sourceY + prefab.heightTiles <=
                                           spritesheet.height() / EditorConfig::TILE_SIZE;
                if (!validBounds) {
                    QMessageBox::warning(this, "Prefab no disponible",
                                         QString("La definición del prefab \"%1\" no es válida.")
                                                 .arg(prefab.name));
                    continue;
                }
                validPrefabs.append(prefab);
            }

            // Add this tileset to the asset browser row.
            tilesets.append(
                    {definition.id, definition.type, definition.name, spritesheet, validPrefabs});
        }
        if (!tilesets.isEmpty()) {
            viewRows.append(tilesets);
        }
    }
    m_assetBrowserScene->setTilesetRows(viewRows);
    ui->tilesetView->horizontalScrollBar()->setValue(0);
    ui->tilesetView->verticalScrollBar()->setValue(0);
}

void MainWindow::setTilesetZoom(int zoomPercent) {
    QPointF sceneCenter = ui->tilesetView->mapToScene(ui->tilesetView->viewport()->rect().center());
    double scale = zoomPercent / 100.0;
    ui->tilesetView->resetTransform();
    ui->tilesetView->scale(scale, scale);
    ui->tilesetView->centerOn(sceneCenter);
    ui->tilesetZoomValue->setText(QString("%1%").arg(zoomPercent));
}

bool MainWindow::eventFilter(QObject* watched, QEvent* event) {
    // Handle hover events for zone buttons to show/hide the subzone drawer
    for (int i = 0; i < m_zones.size(); ++i) {
        if (watched != m_zones[i].button) {
            continue;
        }
        if (event->type() == QEvent::Enter) {
            showSubZoneDrawer(i);
        } else if (event->type() == QEvent::Leave) {
            m_subZoneDrawerCloseTimer->start();
        }
        break;
    }

    bool isDrawerWidget = watched == ui->subZoneDrawerWidget ||
                          watched == ui->subZonesSelectionButtonsWidget ||
                          watched == ui->addSubZoneButton;
    if (isDrawerWidget) {
        if (event->type() == QEvent::Enter) {
            m_subZoneDrawerCloseTimer->stop();
        } else if (event->type() == QEvent::Leave) {
            m_subZoneDrawerCloseTimer->start();
        }
    }

    if (watched == ui->mapView->viewport()) {

        if (event->type() == QEvent::Leave) {
            if (m_mapScene) {
                m_mapScene->clearPlacementPreview();
            }
            event->accept();
            return true;
        }

        // Handle mouse events for panning the map view
        if (event->type() == QEvent::MouseButtonPress) {
            QMouseEvent* mouseEvent = static_cast<QMouseEvent*>(event);
            bool canScrollHorizontally = ui->mapView->horizontalScrollBar()->maximum() >
                                         ui->mapView->horizontalScrollBar()->minimum();
            bool canScrollVertically = ui->mapView->verticalScrollBar()->maximum() >
                                       ui->mapView->verticalScrollBar()->minimum();

            if (mouseEvent->button() == Qt::MiddleButton &&
                (canScrollHorizontally || canScrollVertically)) {
                m_isMapPanning = true;
                m_lastMapPanPosition = mouseEvent->position().toPoint();
                ui->mapView->viewport()->setCursor(Qt::ClosedHandCursor);
            }

        } else if (event->type() == QEvent::MouseMove && m_isMapPanning) {
            QMouseEvent* mouseEvent = static_cast<QMouseEvent*>(event);
            QPoint currentPosition = mouseEvent->position().toPoint();
            QPoint movement = currentPosition - m_lastMapPanPosition;

            ui->mapView->horizontalScrollBar()->setValue(
                    ui->mapView->horizontalScrollBar()->value() - movement.x());
            ui->mapView->verticalScrollBar()->setValue(ui->mapView->verticalScrollBar()->value() -
                                                       movement.y());

            m_lastMapPanPosition = currentPosition;
            mouseEvent->accept();
            if (m_mapScene) {
                m_mapScene->updatePlacementPreview(ui->mapView->mapToScene(currentPosition));
            }

            return true;
        } else if (event->type() == QEvent::MouseButtonRelease && m_isMapPanning) {
            QMouseEvent* mouseEvent = static_cast<QMouseEvent*>(event);

            if (mouseEvent->button() == Qt::MiddleButton) {
                m_isMapPanning = false;
                ui->mapView->viewport()->unsetCursor();
            }
        }

        // Handle mouse wheel events for zooming the map view
        if (event->type() == QEvent::Wheel) {
            QWheelEvent* wheelEvent = static_cast<QWheelEvent*>(event);
            m_pendingWheelZoomDelta += wheelEvent->angleDelta().y();
            int steps = m_pendingWheelZoomDelta / 120;
            m_pendingWheelZoomDelta %= 120;
            if (steps != 0) {
                zoomMapBySteps(steps, wheelEvent->position().toPoint());
            }
            wheelEvent->accept();
            return true;
        }
    }


    return QMainWindow::eventFilter(watched, event);
}

void MainWindow::setMapZoomPreset(int zoomPercent) {
    setMapZoom(zoomPercent, ui->mapView->viewport()->rect().center());
}

void MainWindow::zoomMapIn() { zoomMapBySteps(1, ui->mapView->viewport()->rect().center()); }

void MainWindow::zoomMapOut() { zoomMapBySteps(-1, ui->mapView->viewport()->rect().center()); }

void MainWindow::zoomMapBySteps(int steps, const QPoint& anchorPosition) {
    setMapZoom(m_mapZoomPercent + steps * 10, anchorPosition);
}

void MainWindow::setMapZoom(int zoomPercent, const QPoint& anchorPosition) {
    constexpr int minimumZoomPercent = 25;
    constexpr int maximumZoomPercent = 400;
    m_mapZoomPercent = qBound(minimumZoomPercent, zoomPercent, maximumZoomPercent);

    QGraphicsView* mapView = ui->mapView;
    QPointF scenePosition = mapView->mapToScene(anchorPosition);
    QPoint viewportCenter = mapView->viewport()->rect().center();
    double scale = m_mapZoomPercent / 100.0;

    mapView->resetTransform();
    mapView->scale(scale, scale);

    QPointF centerScenePosition =
            scenePosition - (QPointF(anchorPosition - viewportCenter) / scale);
    mapView->centerOn(centerScenePosition);
    ui->mapViewZoomLabel->setText(QString("%1%").arg(m_mapZoomPercent));
}

void MainWindow::showAssetCategory(const QString& categoryName) {
    if (m_isAssetBrowserOpen && m_currentAssetCategory == categoryName) {
        closeAssetBrowser();
        return;
    }

    m_currentAssetCategory = categoryName;
    displayCategoryTilesets(categoryName);
    openAssetBrowser();
}

void MainWindow::on_btnCategoryTerrain_clicked() { showAssetCategory("Terrain"); }

void MainWindow::on_btnCategoryTerrainDecoration_clicked() {
    showAssetCategory("TerrainDecoration");
}

void MainWindow::on_btnCategoryDungeon_clicked() { showAssetCategory("Dungeon"); }

void MainWindow::on_btnCategoryInterior_clicked() { showAssetCategory("Interior"); }

void MainWindow::on_btnCategoryStructures_clicked() { showAssetCategory("Structures"); }
