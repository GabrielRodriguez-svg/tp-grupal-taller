#include "lobby_window.h"

#include <QFrame>
#include <QLabel>
#include <QLinearGradient>
#include <QPainter>
#include <QVBoxLayout>

namespace {
constexpr int WINDOW_WIDTH = 800;
constexpr int WINDOW_HEIGHT = 600;
constexpr int LOGO_WIDTH = 380;
constexpr int MARGIN = 30;
constexpr const char* BACKGROUND_PATH = ":/background.png";
constexpr const char* LOGO_PATH = ":/logo.png";
}  // namespace

LobbyWindow::LobbyWindow(QWidget* parent):
        QWidget(parent), background(), content(new QVBoxLayout(this)) {
    setFixedSize(WINDOW_WIDTH, WINDOW_HEIGHT);

    const QPixmap original(BACKGROUND_PATH);
    if (!original.isNull()) {
        background =
                original.scaled(size(), Qt::KeepAspectRatioByExpanding, Qt::SmoothTransformation);
    }

    content->setContentsMargins(MARGIN, MARGIN, MARGIN, MARGIN);
}

QVBoxLayout* LobbyWindow::build_panel(int width, int height) {
    QFrame* panel = new QFrame(this);
    panel->setObjectName("lobbyPanel");
    panel->setFixedSize(width, height);

    QVBoxLayout* inner = new QVBoxLayout(panel);

    QLabel* logo = new QLabel(panel);
    logo->setAlignment(Qt::AlignCenter);
    const QPixmap logo_pixmap(LOGO_PATH);
    if (logo_pixmap.isNull()) {
        logo->setText("Stardew Valley");
    } else {
        logo->setPixmap(logo_pixmap.scaledToWidth(LOGO_WIDTH, Qt::SmoothTransformation));
    }
    inner->addWidget(logo);

    content->addStretch();
    content->addWidget(panel, 0, Qt::AlignCenter);
    content->addStretch();

    return inner;
}

void LobbyWindow::paintEvent(QPaintEvent* /* event */) {
    QPainter painter(this);

    if (background.isNull()) {
        QLinearGradient gradient(0, 0, 0, height());
        gradient.setColorAt(0.0, QColor(135, 206, 235));
        gradient.setColorAt(1.0, QColor(245, 222, 179));
        painter.fillRect(rect(), gradient);
        return;
    }

    const int x = (width() - background.width()) / 2;
    const int y = (height() - background.height()) / 2;
    painter.drawPixmap(x, y, background);
}
