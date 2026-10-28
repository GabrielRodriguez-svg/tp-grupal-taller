#include "theme.h"

#include <QApplication>
#include <QFont>
#include <QFontDatabase>

void Theme::apply(QApplication& app) const {
    const int font_id = QFontDatabase::addApplicationFont(":/font.ttf");
    if (font_id != -1) {
        const QStringList families = QFontDatabase::applicationFontFamilies(font_id);
        if (!families.isEmpty()) {
            app.setFont(QFont(families.first(), 14));
        }
    }

    app.setStyleSheet(R"(
        QFrame#lobbyPanel {
            border-image: url(:/panel.png) 70 70 70 70 stretch stretch;
            border-width: 40px;
            padding: 10px;
        }
        QFrame#lobbyPanel QLabel {
            color: #FFEBCD;
            background: transparent;
            font-size: 24px;
            font-weight: bold;
        }
        QLineEdit {
            border-image: url(:/input.png) 30 30 30 30 stretch stretch;
            border-width: 8px;
            background: transparent;
            color: #FFEBCD;
            padding: 0px 8px;
            selection-background-color: #B35500;
        }
        QLineEdit:disabled { color: #A08C70; }
    )");
}
