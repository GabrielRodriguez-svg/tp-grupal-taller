#include "lobby/lobby_frame.h"

#include <QHBoxLayout>
#include <QKeyEvent>
#include <QLinearGradient>
#include <QPainter>
#include <QResizeEvent>
#include <QStackedWidget>
#include <QVBoxLayout>

#include "common/constants.h"
#include "lobby/widgets/image_button.h"

#include "window_size.h"

namespace {
constexpr const char* BACKGROUND_PATH = ":/background.png";
constexpr const char* CLOSE_PATH = ":/close_button.png";
constexpr int CLOSE_SIZE = 30;
constexpr int TOOLBAR_MARGIN = 20;
constexpr int TOOLBAR_SPACING = 10;
}  // namespace

LobbyFrame::LobbyFrame(QWidget* parent):
        QWidget(parent),
        original_background(BACKGROUND_PATH),
        background(),
        stack(new QStackedWidget(this)),
        toolbar(new QWidget(this)) {
    setWindowTitle(GAME_NAME.data());
    setFixedSize(WINDOW_SIZE, WINDOW_SIZE);

    QVBoxLayout* main_layout = new QVBoxLayout(this);
    main_layout->setContentsMargins(0, 0, 0, 0);
    main_layout->addWidget(stack);

    QHBoxLayout* toolbar_layout = new QHBoxLayout(toolbar);
    toolbar_layout->setContentsMargins(0, 0, 0, 0);
    toolbar_layout->setSpacing(TOOLBAR_SPACING);

    ImageButton* close_button = new ImageButton(CLOSE_PATH, "", toolbar);
    close_button->setFixedSize(CLOSE_SIZE, CLOSE_SIZE);
    close_button->setToolTip("SALIR");
    toolbar_layout->addWidget(close_button);

    connect(close_button, &ImageButton::clicked, this, &LobbyFrame::close);
}

void LobbyFrame::add_page(QWidget* page) { stack->addWidget(page); }

void LobbyFrame::show_page(QWidget* page) { stack->setCurrentWidget(page); }

void LobbyFrame::resizeEvent(QResizeEvent* /* event */) {
    if (!original_background.isNull()) {
        background = original_background.scaled(size(), Qt::KeepAspectRatioByExpanding,
                                                Qt::SmoothTransformation);
    }
    place_toolbar();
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

void LobbyFrame::place_toolbar() {
    toolbar->adjustSize();
    toolbar->move(width() - toolbar->width() - TOOLBAR_MARGIN, TOOLBAR_MARGIN);
    toolbar->raise();
}
