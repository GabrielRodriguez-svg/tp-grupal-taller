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
    PaletteScene* paletteScene = new PaletteScene(this);
    QPixmap spritesheet(EditorConfig::DEFAULT_SPRITE_SHEET_PATH);

    paletteScene->setSpritesheet(spritesheet, EditorConfig::DEFAULT_SPRITE_SHEET_NAME);

    ui->paletteView->setScene(paletteScene);
    ui->paletteView->setAlignment(Qt::AlignLeft | Qt::AlignTop);

    ui->paletteView->scale(1.5, 1.5);


    // Connectors
    connect(paletteScene, &PaletteScene::tileSelected, m_mapScene, &MapScene::setCurrentBrush);
    connect(ui->layerComboBox, &QComboBox::currentIndexChanged, m_mapScene,
            &MapScene::setCurrentLayer);
    // connect(ui->saveButton, &QPushButton::clicked, this, &MainWindow::on_saveButton_clicked);
}

MainWindow::~MainWindow() { delete ui; }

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
