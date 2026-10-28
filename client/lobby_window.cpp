#include "lobby_window.h"

#include <QLabel>
#include <QLinearGradient>
#include <QPainter>
#include <QVBoxLayout>

LobbyWindow::LobbyWindow(QWidget* parent):
        QWidget(parent), background(), content(new QVBoxLayout(this)) {
    setFixedSize(800, 600);

    const QPixmap original("../assets/Misc/background.png");
    background = original.scaled(size(), Qt::KeepAspectRatioByExpanding, Qt::SmoothTransformation);

    content->setContentsMargins(60, 30, 60, 30);

    QLabel* logo_label = new QLabel(this);
    logo_label->setAlignment(Qt::AlignCenter);
    const QPixmap logo("../assets/Misc/StardewValley_logo.png");
    logo_label->setPixmap(logo.scaledToWidth(500, Qt::SmoothTransformation));
    content->addWidget(logo_label);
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
