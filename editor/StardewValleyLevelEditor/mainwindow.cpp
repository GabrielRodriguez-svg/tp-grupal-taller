#include "mainwindow.h"

#include "ui_mainwindow.h"

#include "mapscene.h"

MainWindow::MainWindow(QWidget* parent): QMainWindow(parent), ui(new Ui::MainWindow) {
    ui->setupUi(this);

    MapScene* scene = new MapScene(this);

    ui->mapView->setScene(scene);

    ui->mapView->setAlignment(Qt::AlignLeft | Qt::AlignTop);
}

MainWindow::~MainWindow() { delete ui; }
