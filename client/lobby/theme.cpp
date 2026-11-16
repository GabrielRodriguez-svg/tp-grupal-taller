#include "lobby/theme.h"

#include <QApplication>
#include <QFont>
#include <QFontDatabase>

void Theme::apply(QApplication& app) const {
    const char* font_files[] = {":/PixelifySans-Regular.ttf", ":/PixelifySans-Medium.ttf",
                                ":/PixelifySans-SemiBold.ttf", ":/PixelifySans-Bold.ttf"};
    QString family;
    for (const char* path: font_files) {
        const int font_id = QFontDatabase::addApplicationFont(path);
        if (font_id == -1) {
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

    app.setStyleSheet(R"(
        /* Panel central de todas las paginas */
        QFrame#lobbyPanel {
            border-image: url(:/panel.png) 70 70 70 70 stretch stretch;
            border-width: 40px;
            padding: 10px;
        }

        /* Etiquetas dentro del panel: "en el aire" por defecto */
        QFrame#lobbyPanel QLabel {
            color: #FFEBCD;
            background: transparent;
            font-size: 24px;
            font-weight: bold;
        }
        QFrame#lobbyPanel QLabel:disabled { color: #A08C70; }

        QFrame#lobbyPanel QLabel#selectorLabel {
            font-size: 18px;
        }

        /* Etiquetas con frame de sprite: IP, Puerto y los titulos de pagina */
        QFrame#lobbyPanel QLabel#framedLabel,
        QFrame#lobbyPanel QLabel#pageTitle {
            border-image: url(:/title_frame.png) 48 48 48 48 stretch stretch;
            border-width: 12px;
            color: #6B2410;
            font-weight: 700;
        }
        QFrame#lobbyPanel QLabel#framedLabel { padding: 0px 8px; }
        QFrame#lobbyPanel QLabel#pageTitle { padding: 2px 28px; }

        /* Cuadro de vista previa del personaje */
        QFrame#previewFrame {
            border-image: url(:/panel.png) 70 70 70 70 stretch stretch;
            border-width: 24px;
        }

        /* Inputs de texto */
        QLineEdit {
            border-image: url(:/input.png) 30 30 30 30 stretch stretch;
            border-width: 8px;
            background: transparent;
            color: #FFEBCD;
            font-weight: 600;
            padding: 0px 8px;
            selection-background-color: #B35500;
        }
        QLineEdit:disabled { color: #A08C70; }

        /* Listas de partidas. Cada estado declara la misma caja (padding y borde) para que el
           texto no se corra al pasar el mouse o al seleccionar. */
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

        /* La lista de partidas del servidor es solo informativa: sin resaltado al pasar el mouse */
        QListWidget#gameList::item:hover:!selected { background-color: transparent; }

        /* Selector de colores */
        QSlider::handle:horizontal {
            width: 10px;
            margin: -5px 0;
            background: #E9AA44;
            border: 2px solid #56160C;
            border-radius: 3px;
        }
    )");
}
