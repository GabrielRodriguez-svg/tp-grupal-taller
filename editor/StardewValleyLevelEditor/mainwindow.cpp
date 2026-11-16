#include "mainwindow.h"

#include <QFile>
#include <QFileDialog>
#include <QFileInfo>
#include <QFrame>
#include <QMessageBox>
#include <QMouseEvent>
#include <QPixmap>
#include <QPushButton>
#include <QScrollBar>
#include <QWheelEvent>

#include "globals.h"
#include "mapscene.h"
#include "tilesetscene.h"
#include "ui_mainwindow.h"

MainWindow::MainWindow(QWidget* parent):
        QMainWindow(parent),
        ui(new Ui::MainWindow),
        m_mapScene(nullptr),
        m_tilesetScene(nullptr),
        m_activeZoneIndex(-1),
        m_mapZoomPercent(qRound(EditorConfig::UI_ZOOM * 100)),
        m_pendingWheelZoomDelta(0),
        m_hasCenteredMapView(false),
        m_isMapPanning(false) {
    ui->setupUi(this);

    configureMapView();
    configureAssetBrowser();
    initializeZone("Farm", ui->zoneFarmButton);
    initializeZone("House", ui->zoneHouseButton);
    initializeZone("Village", ui->zoneVillageButton);
    initializeZone("Community center", ui->zoneCommunityCenterButton);
    initializeZone("Dungeon", ui->zoneDungeonButton);
    selectZone(0);  // Select the first zone (Farm) by default

    m_isAssetBrowserOpen = false;
    m_currentAssetCategory.clear();

    connectUiSignals();
    setTilesetZoom(ui->tilesetZoomSlider->value());
    setMapZoom(m_mapZoomPercent, ui->mapView->viewport()->rect().center());
}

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

void MainWindow::configureAssetBrowser() {
    ui->assetCategoryFrame->setMinimumWidth(360);
    m_assetCatalog = AssetCatalog::createDefault();
    configureTilesetView();
}


void MainWindow::configureTilesetView() {
    m_tilesetScene = new TilesetScene(this);
    ui->tilesetView->setScene(m_tilesetScene);  // Set the scene for the tileset view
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
    connect(ui->layerComboBox, &QComboBox::currentIndexChanged, m_mapScene,
            &MapScene::setCurrentLayer);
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
    setTilesetZoom(ui->tilesetZoomSlider->value());
    setMapZoom(m_mapZoomPercent, ui->mapView->viewport()->rect().center());
}

MainWindow::~MainWindow() { delete ui; }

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

    int zoneBarWidth = qMin(620, width() - 20);
    ui->zoneSelectorWidget->setGeometry(
            (width() - zoneBarWidth) / 2,
            height() - bottomScrollBarHeight - ui->zoneSelectorWidget->height() - 12, zoneBarWidth,
            ui->zoneSelectorWidget->height());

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

void MainWindow::on_saveButton_clicked() {
    if (m_activeZoneIndex < 0 || m_activeZoneIndex >= m_zones.size()) {
        return;
    }

    Zone& zone = m_zones[m_activeZoneIndex];
    QString suggestedPath = zone.filePath;
    if (suggestedPath.isEmpty()) {
        suggestedPath = zone.name + ".json";
    }
    QString filePath = QFileDialog::getSaveFileName(this, "Guardar " + zone.name, suggestedPath,
                                                    "JSON Files (*.json)");
    if (filePath.isEmpty()) {
        return;
    }
    if (QFileInfo(filePath).suffix().isEmpty()) {
        filePath += ".json";
    }
    QJsonDocument jsonDoc = zone.scene->generateMapJson(zone.name);

    QFile file(filePath);

    if (!file.open(QIODevice::WriteOnly | QIODevice::Text)) {
        QMessageBox::critical(this, "Error", "No se pudo crear el archivo.");
        return;
    }

    const QByteArray jsonData = jsonDoc.toJson(
            QJsonDocument::Indented);  // We can use "Compact" instead if we want smaller file size,
                                       // but it's less human-readable.
    if (file.write(jsonData) != jsonData.size()) {
        QMessageBox::critical(this, "Error", "No se pudo guardar el archivo completo.");
        return;
    }
    file.close();

    zone.filePath = filePath;
    QMessageBox::information(
            this, "Éxito", QString("La zona \"%1\" se ha guardado correctamente.").arg(zone.name));
}

void MainWindow::initializeZone(const QString& name, QPushButton* button) {
    MapScene* scene = new MapScene(this);
    connect(m_tilesetScene, &TilesetScene::tileSelected, scene, &MapScene::setCurrentBrush);
    connect(m_tilesetScene, &TilesetScene::prefabSelected, scene, &MapScene::setCurrentPrefabBrush);

    int index = m_zones.size();
    m_zones.append({name, QString(), scene, button});
    connect(button, &QPushButton::clicked, this, [this, index]() { selectZone(index); });
}

void MainWindow::selectZone(int index) {
    if (index < 0 || index >= m_zones.size()) {
        return;
    }

    m_activeZoneIndex = index;
    m_mapScene = m_zones[index].scene;
    ui->mapView->setScene(m_mapScene);
    m_mapScene->setCurrentLayer(ui->layerComboBox->currentIndex());

    for (int zoneIndex = 0; zoneIndex < m_zones.size(); ++zoneIndex) {
        m_zones[zoneIndex].button->setChecked(zoneIndex == index);
    }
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


void MainWindow::displayCategorySpritesheets(const QString& categoryName) {
    QList<AssetCatalog::SpritesheetRow> categoryRows = m_assetCatalog.value(categoryName);
    QList<QList<SpritesheetViewData>> viewRows;
    for (AssetCatalog::SpritesheetRow& categoryRow: categoryRows) {

        // Create a list of SpritesheetViewData for each row in the category
        QList<SpritesheetViewData> spritesheets;
        for (SpritesheetDefinition& definition: categoryRow) {

            // Load the spritesheet image
            QPixmap spritesheet(definition.imagePath);
            if (spritesheet.isNull() || spritesheet.width() < EditorConfig::TILE_SIZE ||
                spritesheet.height() < EditorConfig::TILE_SIZE) {
                QMessageBox::warning(this, "Tileset no disponible",
                                     QString("No se pudo cargar una hoja de sprites válida: %1")
                                             .arg(definition.imagePath));
                continue;
            }

            // Validate prefabs by checking their bounds and logical tile IDs
            QList<PrefabDefinition> validPrefabs;
            for (PrefabDefinition& prefab: definition.prefabs) {
                bool validBounds = prefab.sourceX >= 0 && prefab.sourceY >= 0 &&
                                   prefab.widthTiles > 0 && prefab.heightTiles > 0 &&
                                   prefab.sourceX + prefab.widthTiles <=
                                           spritesheet.width() / EditorConfig::TILE_SIZE &&
                                   prefab.sourceY + prefab.heightTiles <=
                                           spritesheet.height() / EditorConfig::TILE_SIZE;
                bool validLogicalIds =
                        !definition.logicalId.isEmpty() &&
                        (prefab.logicalTileIds.isEmpty() ||
                         prefab.logicalTileIds.size() == prefab.widthTiles * prefab.heightTiles);
                if (!validBounds || !validLogicalIds) {
                    QMessageBox::warning(this, "Prefab no disponible",
                                         QString("La definición del prefab \"%1\" no es válida.")
                                                 .arg(prefab.name));
                    continue;
                }
                validPrefabs.append(prefab);
            }

            // Here it appends SpritesheetViewData to the spritesheets list
            spritesheets.append({definition.name, definition.logicalId, spritesheet, validPrefabs});
        }
        if (!spritesheets.isEmpty()) {
            viewRows.append(spritesheets);
        }
    }
    m_tilesetScene->setSpritesheetRows(viewRows);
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

    if (watched == ui->mapView->viewport()) {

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
    displayCategorySpritesheets(categoryName);
    openAssetBrowser();
}

void MainWindow::on_btnCategoryGround_clicked() { showAssetCategory("Ground"); }

void MainWindow::on_btnCategoryVegetation_clicked() { showAssetCategory("Vegetation"); }

void MainWindow::on_btnCategoryCavern_clicked() { showAssetCategory("Cavern"); }

void MainWindow::on_btnCategoryStructures_clicked() { showAssetCategory("Structures"); }
