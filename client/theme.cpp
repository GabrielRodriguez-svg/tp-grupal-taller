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
                QListWidget {
            background: rgba(86, 22, 12, 140);
            border: 3px solid #8B4513;
            border-radius: 4px;
            color: #FFEBCD;
            font-size: 18px;
            outline: none;
        }
        QListWidget::item {
            padding: 8px 12px;
            border: 1px solid transparent;
            background-color: transparent;
        }
        QListWidget::item:selected {
            padding: 8px 12px;
            border: 1px solid transparent;
            background-color: #B35500;
            color: #FFEBCD;
        }
        QListWidget::item:hover:!selected {
            padding: 8px 12px;
            border: 1px solid transparent;
            background-color: rgba(179, 85, 0, 90);
        }
        QFrame#lobbyPanel QLabel:disabled { color: #A08C70; }
        QWidget#joinRow { background: transparent; border: none; }
    )");
}
