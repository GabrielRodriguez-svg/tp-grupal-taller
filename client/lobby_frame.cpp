#include "lobby_frame.h"

#include <QKeyEvent>
#include <QLinearGradient>
#include <QPainter>
#include <QResizeEvent>
#include <QStackedWidget>
#include <QVBoxLayout>

namespace {
constexpr const char* BACKGROUND_PATH = ":/background.png";
}

LobbyFrame::LobbyFrame(QWidget* parent):
        QWidget(parent),
        original_background(BACKGROUND_PATH),
        background(),
        stack(new QStackedWidget(this)) {
    setWindowTitle("Stardew Valley");

    QVBoxLayout* layout = new QVBoxLayout(this);
    layout->setContentsMargins(0, 0, 0, 0);
    layout->addWidget(stack);
}

void LobbyFrame::add_page(QWidget* page) { stack->addWidget(page); }

void LobbyFrame::show_page(QWidget* page) { stack->setCurrentWidget(page); }

void LobbyFrame::resizeEvent(QResizeEvent* /* event */) {
    if (original_background.isNull()) {
        return;
    }
    background = original_background.scaled(size(), Qt::KeepAspectRatioByExpanding,
                                            Qt::SmoothTransformation);
}

void LobbyFrame::keyPressEvent(QKeyEvent* event) {
    if (event->key() == Qt::Key_Escape) {
        close();
        return;
    }
    QWidget::keyPressEvent(event);
}

void LobbyFrame::paintEvent(QPaintEvent* /* event */) {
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
