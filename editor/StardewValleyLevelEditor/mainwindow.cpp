#include "mainwindow.h"

#include <QCursor>
#include <QDir>
#include <QFile>
#include <QFileDialog>
#include <QFileInfo>
#include <QFrame>
#include <QHBoxLayout>
#include <QJsonArray>
#include <QJsonDocument>
#include <QJsonObject>
#include <QJsonParseError>
#include <QLayoutItem>
#include <QMessageBox>
#include <QMouseEvent>
#include <QPixmap>
#include <QPushButton>
#include <QSaveFile>
#include <QScrollBar>
#include <QTimer>
#include <QVBoxLayout>
#include <QWheelEvent>

#include "assetbrowserscene.h"
#include "globals.h"
#include "mapscene.h"
#include "triggermanager.h"
#include "ui_mainwindow.h"

namespace {
QHash<QString, QPixmap> buildTileImageLookup(const AssetCatalog::CategoryMap& catalog) {
    QHash<QString, QPixmap> tileImages;

    for (const QList<AssetCatalog::TilesetRow>& rows: catalog) {
        for (const AssetCatalog::TilesetRow& row: rows) {
            for (const TilesetDefinition& definition: row) {
                const QPixmap spritesheetImage(definition.imagePath);
                if (spritesheetImage.isNull()) {
                    continue;
                }

                for (int y = 0; y < definition.rows; ++y) {
                    for (int x = 0; x < definition.columns; ++x) {
                        const QString tileReference =
                                QString("%1:%2,%3").arg(definition.id).arg(x).arg(y);
                        const QPixmap tileImage = spritesheetImage.copy(
                                x * definition.tileSize, y * definition.tileSize,
                                definition.tileSize, definition.tileSize);
                        if (!tileImage.isNull()) {
                            tileImages.insert(tileReference, tileImage);
                        }
                    }
                }
            }
        }
    }

    return tileImages;
}

QHash<QString, PrefabDefinition> buildPrefabLookup(const AssetCatalog::CategoryMap& catalog) {
    QHash<QString, PrefabDefinition> prefabs;

    for (const QList<AssetCatalog::TilesetRow>& rows: catalog) {
        for (const AssetCatalog::TilesetRow& row: rows) {
            for (const TilesetDefinition& definition: row) {
                for (const PrefabDefinition& prefab: definition.prefabs) {
                    prefabs.insert(QString("%1/%2").arg(definition.id, prefab.id), prefab);
                }
            }
        }
    }

    return prefabs;
}
}  // namespace

MainWindow::MainWindow(QWidget* parent):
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
        m_lastZoneSaveDirectory(),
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
    initializeZone("Farm", 0, "farm.json", ui->zoneFarmButton);
    initializeZone("House", 1, "house.json", ui->zoneHouseButton);
    initializeZone("Village", 2, "village.json", ui->zoneVillageButton);
    initializeZone("Dungeon", 3, "dungeon.json", ui->zoneDungeonButton);
    initializeZone("Community center", 4, "community_center.json", ui->zoneCommunityCenterButton);
    selectZone(0);  // Select the first zone (Farm) by default

    m_isAssetBrowserOpen = false;
    m_currentAssetCategory.clear();

    connectUiSignals();
    setTilesetZoom(ui->tilesetZoomSlider->value());
    setMapZoom(m_mapZoomPercent, ui->mapView->viewport()->rect().center());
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
    ui->subZoneButtonsWidget->installEventFilter(this);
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
    connect(ui->saveButton, &QPushButton::clicked, this, &MainWindow::saveActiveZone);
    connect(ui->loadButton, &QPushButton::clicked, this, &MainWindow::loadActiveZone);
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

    int drawerWidth = ui->assetCategoryFrame->width() + ui->leftStripWidget->width();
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

void MainWindow::saveActiveZone() {
    if (m_activeZoneIndex < 0 || m_activeZoneIndex >= m_zones.size()) {
        return;
    }
    if (!ensureTriggerPlacementInactive()) {
        return;
    }

    QString initialDirectory =
            m_lastZoneSaveDirectory.isEmpty() ? QDir::currentPath() : m_lastZoneSaveDirectory;
    QString outputDirectory = QFileDialog::getExistingDirectory(
            this, "Seleccionar carpeta para guardar la zona", initialDirectory,
            QFileDialog::ShowDirsOnly | QFileDialog::DontResolveSymlinks);
    if (outputDirectory.isEmpty()) {
        return;
    }

    const Zone& zone = m_zones[m_activeZoneIndex];
    QJsonObject zoneObject;
    zoneObject["format_version"] = 3;
    zoneObject["type"] = zone.type;
    zoneObject["width"] = EditorConfig::MAP_WIDTH;
    zoneObject["height"] = EditorConfig::MAP_HEIGHT;

    QJsonArray subZonesArray;
    for (const SubZone& subZone: zone.subZones) {
        QJsonObject subZoneObject = subZone.scene->generateSubZoneJson(subZone.id);
        subZoneObject["triggers"] = m_triggerManager->triggersForSubZone(zone.type, subZone.id);
        subZonesArray.append(subZoneObject);
    }
    zoneObject["subzones"] = subZonesArray;

    QJsonObject mapObject;
    mapObject["format_version"] = 2;
    mapObject["id"] = 0;
    mapObject["name"] = "Mapa de ejemplo";
    QJsonArray zonesArray;
    for (const Zone& mapZone: m_zones) {
        QJsonObject zoneReference;
        zoneReference["file"] = mapZone.fileName;
        zonesArray.append(zoneReference);
    }
    mapObject["zones"] = zonesArray;

    auto writeJsonFile = [](const QString& filePath, const QJsonDocument& document,
                            QString& errorMessage) {
        QSaveFile file(filePath);
        if (!file.open(QIODevice::WriteOnly | QIODevice::Text)) {
            errorMessage = file.errorString();
            return false;
        }

        const QByteArray jsonData = document.toJson(QJsonDocument::Indented);
        if (file.write(jsonData) != jsonData.size()) {
            errorMessage = file.errorString();
            file.cancelWriting();
            return false;
        }
        if (!file.commit()) {
            errorMessage = file.errorString();
            return false;
        }
        return true;
    };

    QDir directory(outputDirectory);
    QString errorMessage;
    if (!writeJsonFile(directory.filePath(zone.fileName), QJsonDocument(zoneObject),
                       errorMessage)) {
        QMessageBox::critical(this, "Error",
                              QString("No se pudo guardar la zona: %1").arg(errorMessage));
        return;
    }
    if (!writeJsonFile(directory.filePath("map.json"), QJsonDocument(mapObject), errorMessage)) {
        QMessageBox::critical(this, "Error",
                              QString("La zona se guardó, pero no se pudo actualizar map.json: %1")
                                      .arg(errorMessage));
        return;
    }

    m_lastZoneSaveDirectory = outputDirectory;
    QMessageBox::information(this, "Éxito",
                             QString("La zona \"%1\" se guardó correctamente.").arg(zone.name));
}

void MainWindow::loadActiveZone() {
    if (m_activeZoneIndex < 0 || m_activeZoneIndex >= m_zones.size()) {
        return;
    }
    if (!ensureTriggerPlacementInactive()) {
        return;
    }

    const QString filePath =
            QFileDialog::getOpenFileName(this, "Seleccionar zona para cargar",
                                         m_lastZoneSaveDirectory, "Archivos JSON (*.json)");
    if (filePath.isEmpty()) {
        return;
    }

    QFile file(filePath);
    if (!file.open(QIODevice::ReadOnly)) {
        QMessageBox::critical(this, "Error",
                              QString("No se pudo abrir la zona: %1").arg(file.errorString()));
        return;
    }

    QJsonParseError parseError;
    const QJsonDocument document = QJsonDocument::fromJson(file.readAll(), &parseError);
    if (parseError.error != QJsonParseError::NoError || !document.isObject()) {
        QMessageBox::critical(this, "Error",
                              QString("El archivo de zona no es un JSON valido: %1")
                                      .arg(parseError.errorString()));
        return;
    }

    const QJsonObject zoneObject = document.object();
    const int formatVersion = zoneObject.value("format_version").toInt(-1);
    const int zoneType = zoneObject.value("type").toInt(-1);
    const int width = zoneObject.value("width").toInt(-1);
    const int height = zoneObject.value("height").toInt(-1);

    if (formatVersion != 3) {
        QMessageBox::warning(this, "Version incompatible",
                             "Solo se pueden cargar zonas con formato version 3.");
        return;
    }

    int loadedZoneIndex = -1;
    for (int i = 0; i < m_zones.size(); ++i) {
        if (m_zones.at(i).type == zoneType) {
            loadedZoneIndex = i;
            break;
        }
    }

    if (width < 1 || width > EditorConfig::MAP_WIDTH || height < 1 ||
        height > EditorConfig::MAP_HEIGHT) {
        QMessageBox::warning(this, "Zona invalida",
                             "Las dimensiones del archivo no son compatibles con el editor.");
        return;
    }

    const QJsonArray subZonesArray = zoneObject.value("subzones").toArray();
    if (subZonesArray.isEmpty()) {
        QMessageBox::warning(this, "Zona invalida", "El archivo no contiene subzonas.");
        return;
    }

    struct LoadedSubZone {
        int id;
        MapScene* scene;
    };
    QVector<LoadedSubZone> loadedSubZones;

    // Lookups for tile images and prefabs based on the loaded asset catalog
    const QHash<QString, QPixmap> tileImages = buildTileImageLookup(m_assetCatalog);
    const QHash<QString, PrefabDefinition> prefabs = buildPrefabLookup(m_assetCatalog);

    int unresolvedTileCount = 0;
    int savedTriggerCount = 0;
    QString errorMessage;
    auto deleteLoadedScenes = [&loadedSubZones]() {
        for (const LoadedSubZone& subZone: loadedSubZones) {
            delete subZone.scene;
        }
        loadedSubZones.clear();
    };

    for (const QJsonValue& subZoneValue: subZonesArray) {
        if (!subZoneValue.isObject()) {
            errorMessage = "Una subzona tiene un formato invalido.";
            deleteLoadedScenes();
            QMessageBox::warning(this, "Zona invalida", errorMessage);
            return;
        }

        QJsonObject subZoneObject = subZoneValue.toObject();
        const int expectedId = loadedSubZones.size() + 1;
        const int subZoneId = subZoneObject.value("subzone").toInt(-1);
        if (subZoneId != expectedId) {
            errorMessage = "Las subzonas deben tener IDs consecutivos desde 1.";
            deleteLoadedScenes();
            QMessageBox::warning(this, "Zona invalida", errorMessage);
            return;
        }

        MapScene* scene = new MapScene(this);
        loadedSubZones.append({subZoneId, scene});
        savedTriggerCount += subZoneObject.value("triggers").toArray().size();
        if (!scene->loadSubZoneJson(subZoneObject, width, height, tileImages, prefabs,
                                    unresolvedTileCount, errorMessage)) {
            deleteLoadedScenes();
            QMessageBox::warning(this, "Zona invalida", errorMessage);
            return;
        }
    }

    Zone& zone = m_zones[loadedZoneIndex];
    const QVector<SubZone> previousSubZones = zone.subZones;
    for (const SubZone& subZone: previousSubZones) {
        m_triggerManager->unregisterScene(subZone.scene);
    }

    zone.subZones.clear();
    for (const LoadedSubZone& subZone: loadedSubZones) {
        zone.subZones.append({subZone.id, subZone.scene});
        connect(m_assetBrowserScene, &AssetBrowserScene::tileSelected, subZone.scene,
                &MapScene::setCurrentBrush);
        connect(m_assetBrowserScene, &AssetBrowserScene::prefabSelected, subZone.scene,
                &MapScene::setCurrentPrefabBrush);
        m_triggerManager->registerScene(subZone.scene);
    }

    selectSubZone(loadedZoneIndex, zone.subZones.first().id);
    if (m_subZoneDrawerZoneIndex == loadedZoneIndex) {
        populateSubZoneButtons(loadedZoneIndex);
    }
    for (const SubZone& subZone: previousSubZones) {
        delete subZone.scene;
    }

    m_lastZoneSaveDirectory = QFileInfo(filePath).absolutePath();
    if (unresolvedTileCount > 0 || savedTriggerCount > 0) {
        QString warningMessage =
                QString("La zona \"%1\" se cargo. %2 tiles no pudieron resolverse y %3 "
                        "triggers guardados no se cargan.")
                        .arg(zone.name)
                        .arg(unresolvedTileCount)
                        .arg(savedTriggerCount);
        QMessageBox::warning(this, "Zona cargada parcialmente", warningMessage);
        return;
    }
    QMessageBox::information(this, "Éxito",
                             QString("La zona \"%1\" se cargó correctamente.").arg(zone.name));
}

void MainWindow::initializeZone(const QString& name, int type, const QString& fileName,
                                QPushButton* button) {
    int index = m_zones.size();
    m_zones.append({name, type, fileName, button, {}});
    button->installEventFilter(this);
    connect(button, &QPushButton::clicked, this, [this, index]() {
        if (!ensureTriggerPlacementInactive()) {
            return;
        }
        selectZone(index);
        hideSubZoneDrawer();
    });
    createSubZone(index, false);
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
    MapScene* scene = new MapScene(this);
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
        const QList<QPushButton*> buttons = ui->subZoneButtonsWidget->findChildren<QPushButton*>();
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
    QVBoxLayout* layout = qobject_cast<QVBoxLayout*>(ui->subZoneButtonsWidget->layout());
    while (QLayoutItem* item = layout->takeAt(0)) {
        delete item->widget();
        delete item;
    }

    for (int i = zone.subZones.size() - 1; i >= 0; --i) {
        const SubZone& subZone = zone.subZones.at(i);
        QWidget* row = new QWidget(ui->subZoneButtonsWidget);
        QHBoxLayout* rowLayout = new QHBoxLayout(row);
        rowLayout->setContentsMargins(0, 0, 0, 0);
        rowLayout->setSpacing(4);

        // SubZone select button
        QPushButton* button = new QPushButton(QString("Subzona %1").arg(subZone.id), row);
        button->setCheckable(true);
        button->setFixedHeight(40);
        button->setProperty("subZoneId", subZone.id);
        button->setProperty("subZoneSelectButton", true);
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

        // Trigger add button
        QPushButton* triggerButton = new QPushButton("+", row);
        triggerButton->setFixedSize(40, 40);
        triggerButton->setProperty("subZoneId", subZone.id);
        triggerButton->setToolTip(QString("Crear trigger desde la subzona activa hacia %1")
                                          .arg(subZoneLabel(zoneIndex, subZone.id)));
        triggerButton->setAccessibleName(triggerButton->toolTip());
        triggerButton->installEventFilter(this);

        connect(triggerButton, &QPushButton::clicked, this,
                [this, zoneIndex, id = subZone.id]() { startTriggerPlacement(zoneIndex, id); });
        rowLayout->addWidget(triggerButton);

        row->installEventFilter(this);
        layout->addWidget(row);
    }

    ui->subZoneDrawerWidget->setFixedHeight((zone.subZones.size() + 1) * 40 +
                                            zone.subZones.size() * layout->spacing() +
                                            ui->subZoneDrawerLayout->contentsMargins().top() +
                                            ui->subZoneDrawerLayout->contentsMargins().bottom() +
                                            ui->subZoneDrawerLayout->spacing());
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
    return QString("%1 - Subzona %2").arg(m_zones.at(zoneIndex).name).arg(subZoneId);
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
                          watched == ui->subZoneButtonsWidget || watched == ui->addSubZoneButton;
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

void MainWindow::on_btnCategoryGround_clicked() { showAssetCategory("Ground"); }

void MainWindow::on_btnCategoryVegetation_clicked() { showAssetCategory("Vegetation"); }

void MainWindow::on_btnCategoryCavern_clicked() { showAssetCategory("Cavern"); }

void MainWindow::on_btnCategoryStructures_clicked() { showAssetCategory("Structures"); }
