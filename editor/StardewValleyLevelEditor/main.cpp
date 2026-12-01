#include <QApplication>
#include <QDebug>
#include <QFontDatabase>

#include "ui/main_menu.h"

void loadApplicationFont(const QString& resourcePath, int pointSize = 12) {
    int fontId = QFontDatabase::addApplicationFont(resourcePath);

    QStringList families = QFontDatabase::applicationFontFamilies(fontId);

    QApplication::setFont(QFont(families.first(), pointSize));
}

int main(int argc, char* argv[]) {
    QApplication a(argc, argv);

    loadApplicationFont(":/fonts/editundo.ttf");

    MainMenu w;
    w.show();

    return a.exec();
}
