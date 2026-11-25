#include "mainmenu.h"

#include <QFileDialog>
#include <QInputDialog>
#include <QLineEdit>
#include <QMessageBox>
#include <QPushButton>

#include "mainwindow.h"
#include "ui_mainmenu.h"

MainMenu::MainMenu(QWidget* parent): QMainWindow(parent), ui(new Ui::MainMenu) {
    ui->setupUi(this);

    connect(ui->newMapButton, &QPushButton::clicked, this, &MainMenu::onNewMapClicked);
    connect(ui->loadMapButton, &QPushButton::clicked, this, &MainMenu::onLoadMapClicked);
    connect(ui->exitButton, &QPushButton::clicked, this, &MainMenu::close);
}

MainMenu::~MainMenu() { delete ui; }

void MainMenu::onNewMapClicked() {
    bool ok = false;
    const QString mapName = QInputDialog::getText(this, "Nuevo mapa", "Nombre del mapa:",
                                                  QLineEdit::Normal, "Mi Mapa", &ok);
    if (!ok) {
        return;
    }
    if (mapName.trimmed().isEmpty()) {
        QMessageBox::warning(this, "Nombre inválido", "El mapa debe tener un nombre.");
        return;
    }

    MainWindow* editorWindow = new MainWindow(mapName.trimmed());
    editorWindow->setAttribute(Qt::WA_DeleteOnClose);
    editorWindow->show();
    close();
}

void MainMenu::onLoadMapClicked() {
    const QString filePath =
            QFileDialog::getOpenFileName(this, "Cargar mapa", QString(),
                                         "Archivo de mapa (map.json);;Archivos JSON (*.json)");
    if (filePath.isEmpty()) {
        return;
    }

    MainWindow* editorWindow = new MainWindow(QString(), false);
    QString errorMessage;
    if (!editorWindow->loadMapFromFile(filePath, errorMessage)) {
        delete editorWindow;
        QMessageBox::warning(this, "Error al cargar mapa", errorMessage);
        return;
    }

    editorWindow->setAttribute(Qt::WA_DeleteOnClose);
    editorWindow->show();
    close();
}
