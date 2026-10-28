#include "theme.h"

#include <QApplication>
#include <QFont>
#include <QFontDatabase>

void Theme::apply(QApplication& app) const {
    const int font_id = QFontDatabase::addApplicationFont("../assets/Misc/Stardew_Valley.ttf");
    if (font_id != -1) {
        const QStringList families = QFontDatabase::applicationFontFamilies(font_id);
        if (!families.isEmpty()) {
            app.setFont(QFont(families.first(), 14));
        }
    }

    app.setStyleSheet(R"(
        QLabel { color: #56160C; }
        QPushButton {
            background-color: #F5DEB3;
            color: #56160C;
            border: 3px solid #8B4513;
            padding: 8px 16px;
        }
        QPushButton:hover { background-color: #FFEBCD; }
        QPushButton:pressed { background-color: #D2B48C; }
        QLineEdit {
            background-color: #FFEBCD;
            color: #56160C;
            border: 3px solid #8B4513;
            padding: 6px;
        }
    )");
}
