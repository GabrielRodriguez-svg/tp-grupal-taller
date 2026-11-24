#include <QApplication>
#include <QDebug>
#include <QFontDatabase>

#include "mainwindow.h"

void loadApplicationFont(const QString& resourcePath, int pointSize = 12)
{
    int fontId = QFontDatabase::addApplicationFont(resourcePath);

    QStringList families = QFontDatabase::applicationFontFamilies(fontId);

    QApplication::setFont(QFont(families.first(), pointSize));
}

int main(int argc, char* argv[]) {
    QApplication a(argc, argv);

    loadApplicationFont(":/fonts/editundo.ttf");

    MainWindow w;
    w.show();

    return a.exec();
}

