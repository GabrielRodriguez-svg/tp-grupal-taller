#include "lobby/theme.h"

#include <QApplication>
#include <QDebug>
#include <QFile>
#include <QFont>
#include <QFontDatabase>

void Theme::apply(QApplication& app) const {
    const char* font_files[] = {":/PixelifySans-Regular.ttf", ":/PixelifySans-Medium.ttf",
                                ":/PixelifySans-SemiBold.ttf", ":/PixelifySans-Bold.ttf"};
    QString family;
    for (const char* path: font_files) {
        const int font_id = QFontDatabase::addApplicationFont(path);
        if (font_id == -1) {
            qWarning() << "No se pudo cargar la fuente" << path;
            continue;
        }
        const QStringList families = QFontDatabase::applicationFontFamilies(font_id);
        if (family.isEmpty() && !families.isEmpty()) {
            family = families.first();
        }
    }
    if (!family.isEmpty()) {
        app.setFont(QFont(family, 14));
    }

    QFile style_file(":/theme.qss");
    if (!style_file.open(QIODevice::ReadOnly | QIODevice::Text)) {
        qWarning() << "No se pudo abrir la hoja de estilos :/theme.qss";
        return;
    }
    app.setStyleSheet(QString::fromUtf8(style_file.readAll()));
}
