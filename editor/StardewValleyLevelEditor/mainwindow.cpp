#include "mainwindow.h"

#include <QFile>
#include <QFileDialog>
#include <QFrame>
#include <QMessageBox>
#include <QMouseEvent>
#include <QPixmap>
#include <QScrollBar>
#include <QWheelEvent>

#include "globals.h"
#include "mapscene.h"
#include "tilesetscene.h"
#include "ui_mainwindow.h"

MainWindow::MainWindow(QWidget* parent):
        QMainWindow(parent),
        ui(new Ui::MainWindow),
        m_mapZoomPercent(qRound(EditorConfig::UI_ZOOM * 100)),
        m_pendingWheelZoomDelta(0),
        m_hasCenteredMapView(false),
        m_isMapPanning(false) {
    ui->setupUi(this);

    // MapView
    m_mapScene = new MapScene(this);
    ui->mapView->setScene(m_mapScene);
    ui->mapView->setAlignment(Qt::AlignCenter);
    ui->mapView->setTransformationAnchor(QGraphicsView::NoAnchor);
    ui->mapView->setResizeAnchor(QGraphicsView::AnchorViewCenter);
    ui->mapView->viewport()->installEventFilter(this);

    // Asset browser
    ui->assetCategoryFrame->setMinimumWidth(360);
    // Each inner list defines one row in the category's spritesheet view.
    m_categoryTilesets.insert("Ground",
                              {TilesetRow{{"Camino de Tierra", ":/DirtPath.png"},
                                          {"Bordes del Suelo", ":/GroundBordered&Borders.png"}},
                               TilesetRow{{"Suelo", ":/SimpleGround.png"},
                                          {"Esquinas del Suelo", ":/GroundCornered&Corners.png"}}});
    m_categoryTilesets.insert("Vegetation", {});
    m_categoryTilesets.insert("Cavern", {});
    m_categoryTilesets.insert("Structures", {TilesetRow{{"Vallas", ":/Fences.png"}}});

    m_tilesetScene = new TilesetScene(this);
    ui->tilesetView->setScene(m_tilesetScene);  // Set the scene for the tileset view
    ui->tilesetView->setAlignment(Qt::AlignLeft | Qt::AlignTop);  // Align to top-left corner
    ui->tilesetView->setTransformationAnchor(
            QGraphicsView::NoAnchor);  // Prevent automatic scaling when resizing
    ui->tilesetView->setResizeAnchor(QGraphicsView::NoAnchor);  // Prevent automatic resizing of the
                                                                // scene when the view is resized
    ui->tilesetView->setFrameShape(QFrame::NoFrame);            // Remove the frame around the view
    ui->tilesetView->setDragMode(QGraphicsView::NoDrag);        // Disable dragging of the view
    ui->tilesetView->setHorizontalScrollBarPolicy(Qt::ScrollBarAsNeeded);
    ui->tilesetView->setVerticalScrollBarPolicy(Qt::ScrollBarAsNeeded);

    m_isAssetBrowserOpen = false;
    m_currentAssetCategory = "";


    // Connectors
    connect(m_tilesetScene, &TilesetScene::tileSelected, m_mapScene, &MapScene::setCurrentBrush);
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
    connect(ui->saveButton, &QPushButton::clicked, this, &MainWindow::on_saveButton_clicked);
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
    QString filePath =
            QFileDialog::getSaveFileName(this, "Guardar Mapa JSON", "", "JSON Files (*.json)");
    if (filePath.isEmpty()) {
        return;
    }
    QJsonDocument jsonDoc = m_mapScene->generateMapJson();

    QFile file(filePath);

    if (!file.open(QIODevice::WriteOnly | QIODevice::Text)) {
        QMessageBox::critical(this, "Error", "No se pudo crear el archivo.");
        return;
    }

    file.write(jsonDoc.toJson(
            QJsonDocument::Indented));  // We can use "Compact" instead if we want smaller files
    file.close();

    QMessageBox::information(this, "Éxito", "El mapa se ha guardado correctamente.");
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
    QList<TilesetRow> tilesetRows = m_categoryTilesets.value(categoryName);
    QList<QList<QPair<QString, QPixmap>>> spritesheetRows;
    for (TilesetRow& tilesetRow: tilesetRows) {
        QList<QPair<QString, QPixmap>> spritesheets;
        for (TilesetSource& tileset: tilesetRow) {
            QPixmap spritesheet(tileset.second);
            if (spritesheet.isNull() || spritesheet.width() < EditorConfig::TILE_SIZE ||
                spritesheet.height() < EditorConfig::TILE_SIZE) {
                QMessageBox::warning(this, "Tileset no disponible",
                                     QString("No se pudo cargar una hoja de sprites válida: %1")
                                             .arg(tileset.second));
                continue;
            }
            spritesheets.append(qMakePair(tileset.first, spritesheet));
        }
        if (!spritesheets.isEmpty()) {
            spritesheetRows.append(spritesheets);
        }
    }
    m_tilesetScene->setSpritesheetRows(spritesheetRows);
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
