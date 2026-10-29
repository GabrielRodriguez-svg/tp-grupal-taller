#include "mainwindow.h"

#include <QDirIterator>
#include <QFile>
#include <QFileDialog>
#include <QGraphicsPixmapItem>
#include <QMessageBox>

#include "globals.h"
#include "mapscene.h"
#include "palettescene.h"
#include "ui_mainwindow.h"

MainWindow::MainWindow(QWidget* parent): QMainWindow(parent), ui(new Ui::MainWindow) {
    ui->setupUi(this);

    // MapView
    m_mapScene = new MapScene(this);
    ui->mapView->setScene(m_mapScene);
    ui->mapView->setAlignment(Qt::AlignLeft | Qt::AlignTop);

    ui->mapView->scale(EditorConfig::UI_ZOOM, EditorConfig::UI_ZOOM);

    // TilePalette
    m_paletteScene = new PaletteScene(this);

    ui->paletteView->setScene(m_paletteScene);
    ui->paletteView->setAlignment(Qt::AlignLeft | Qt::AlignTop);

    // ui->paletteView->scale(1.5, 1.5);
    m_isTilePaletteDrawerOpen = false;
    m_currentActiveTileSet = "";


    // Connectors
    connect(m_paletteScene, &PaletteScene::tileSelected, m_mapScene, &MapScene::setCurrentBrush);
    connect(ui->layerComboBox, &QComboBox::currentIndexChanged, m_mapScene,
            &MapScene::setCurrentLayer);
    // connect(ui->saveButton, &QPushButton::clicked, this, &MainWindow::on_saveButton_clicked);
}

MainWindow::~MainWindow() { delete ui; }

void MainWindow::resizeEvent(QResizeEvent* event) {
    QMainWindow::resizeEvent(event);

    ui->mapView->setGeometry(0, 0, width(), height());
    ui->topBarWidget->setGeometry(0, 0, width(), ui->topBarWidget->height());
    
    int stripY = ui->topBarWidget->height();
    int drawerHeight = height() - stripY;

    int drawerWidth = ui->paletteFrame->width() + ui->leftStripWidget->width();
    ui->tilePaletteDrawerWidget->resize(drawerWidth, drawerHeight);
    int targetX = m_isTilePaletteDrawerOpen ? 0 : -ui->paletteFrame->width();
    ui->tilePaletteDrawerWidget->move(targetX, stripY);
}

void MainWindow::showEvent(QShowEvent* event) {
    QMainWindow::showEvent(event);

    if (!m_isTilePaletteDrawerOpen) {
        int targetX = -ui->paletteFrame->width();
        ui->tilePaletteDrawerWidget->move(targetX, ui->topBarWidget->height());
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

void MainWindow::animateTilePaletteDrawer(int targetX, QEasingCurve::Type easing) {
    // Animation logic
    QPropertyAnimation* animation = new QPropertyAnimation(ui->tilePaletteDrawerWidget, "pos");
    animation->setDuration(300);  // 300ms
    animation->setStartValue(ui->tilePaletteDrawerWidget->pos());
    animation->setEndValue(QPoint(targetX, ui->tilePaletteDrawerWidget->y()));
    animation->setEasingCurve(easing);
    animation->start(QAbstractAnimation::DeleteWhenStopped);
}

void MainWindow::openTilePaletteDrawer() {
    if (m_isTilePaletteDrawerOpen)
        return;

    animateTilePaletteDrawer(0, QEasingCurve::OutCubic);
    m_isTilePaletteDrawerOpen = true;
}
void MainWindow::closeTilePaletteDrawer() {
    if (!m_isTilePaletteDrawerOpen)
        return;

    animateTilePaletteDrawer(-ui->paletteFrame->width(), QEasingCurve::InCubic);
    m_isTilePaletteDrawerOpen = false;
}


void MainWindow::loadTileset(const QString& imagePath, const QString& sheetName) {
    QPixmap sheet(imagePath);
    m_paletteScene->setSpritesheet(sheet, sheetName);
    ui->paletteView->setSceneRect(sheet.rect());
}

void MainWindow::on_btnTileSetGround_clicked() {
    if (m_isTilePaletteDrawerOpen && m_currentActiveTileSet == "Ground") {
        closeTilePaletteDrawer();
        return;
    }

    loadTileset(":/ground_01_16x16.png", "ground_01_16x16.png");
    m_currentActiveTileSet = "Ground";

    openTilePaletteDrawer();
}

void MainWindow::on_btnTileSetCavern_clicked() {
    if (m_isTilePaletteDrawerOpen && m_currentActiveTileSet == "Cavern") {
        closeTilePaletteDrawer();
        return;
    }

    loadTileset(":/Dungeon_Tileset.png", "Dungeon_Tileset.png");
    m_currentActiveTileSet = "Cavern";

    openTilePaletteDrawer();
}
