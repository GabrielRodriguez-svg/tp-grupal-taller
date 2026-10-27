#include "mainwindow.h"

#include <QDirIterator>
#include <QGraphicsPixmapItem>

#include "mapscene.h"
#include "palettescene.h"
#include "ui_mainwindow.h"

MainWindow::MainWindow(QWidget* parent): QMainWindow(parent), ui(new Ui::MainWindow) {
    ui->setupUi(this);

    // MapView
    MapScene* mapScene = new MapScene(this);
    ui->mapView->setScene(mapScene);
    ui->mapView->setAlignment(Qt::AlignLeft | Qt::AlignTop);

    // TilePalette
    PaletteScene* paletteScene = new PaletteScene(this);
    QPixmap spritesheet(":/ground_01_16x16.png");

    paletteScene->setSpritesheet(spritesheet);

    ui->paletteView->setScene(paletteScene);
    ui->paletteView->setAlignment(Qt::AlignLeft | Qt::AlignTop);


    // Connectors
    connect(paletteScene, &PaletteScene::tileSelected, mapScene, &MapScene::setCurrentBrush);
    connect(ui->layerComboBox, &QComboBox::currentIndexChanged, mapScene,
            &MapScene::setCurrentLayer);
}

MainWindow::~MainWindow() { delete ui; }
