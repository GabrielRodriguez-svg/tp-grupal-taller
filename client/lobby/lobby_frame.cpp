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
constexpr const char* SETTINGS_PATH = ":/settings_button.png";
constexpr const char* VOLUME_ON_PATH = ":/volume_on_button.png";
constexpr const char* VOLUME_OFF_PATH = ":/volume_off_button.png";
constexpr int TOOLBAR_BUTTON_SIZE = 40;
constexpr int TOOLBAR_MARGIN = 8;
constexpr int TOOLBAR_SPACING = 10;
}  // namespace

LobbyFrame::LobbyFrame(QWidget* parent):
        QWidget(parent),
        original_background(BACKGROUND_PATH),
        background(),
        stack(new QStackedWidget(this)),
        toolbar(new QWidget(this)) {
    setWindowTitle(GAME_NAME.data());
    setFixedSize(WINDOW_WIDTH, WINDOW_HEIGHT);

    QVBoxLayout* main_layout = new QVBoxLayout(this);
    main_layout->setContentsMargins(0, 0, 0, 0);
    main_layout->addWidget(stack);

    QHBoxLayout* toolbar_layout = new QHBoxLayout(toolbar);
    toolbar_layout->setContentsMargins(0, 0, 0, 0);
    toolbar_layout->setSpacing(TOOLBAR_SPACING);

    ImageButton* volume_on = new ImageButton(VOLUME_ON_PATH, "", toolbar);
    ImageButton* volume_off = new ImageButton(VOLUME_OFF_PATH, "", toolbar);
    ImageButton* settings_button = new ImageButton(SETTINGS_PATH, "", toolbar);
    ImageButton* close_button = new ImageButton(CLOSE_PATH, "", toolbar);

    for (ImageButton* button: {volume_on, volume_off, settings_button, close_button}) {
        button->setFixedSize(TOOLBAR_BUTTON_SIZE, TOOLBAR_BUTTON_SIZE);
        toolbar_layout->addWidget(button);
    }

    volume_on->setToolTip("SILENCIAR");
    volume_off->setToolTip("ACTIVAR SONIDO");
    settings_button->setToolTip("CONFIGURACION");
    close_button->setToolTip("SALIR");
    volume_off->hide();

    connect(volume_on, &ImageButton::clicked, this, [this, volume_on, volume_off]() {
        volume_on->hide();
        volume_off->show();
        emit mute_toggled(true);
    });
    connect(volume_off, &ImageButton::clicked, this, [this, volume_on, volume_off]() {
        volume_off->hide();
        volume_on->show();
        emit mute_toggled(false);
    });
    connect(settings_button, &ImageButton::clicked, this, &LobbyFrame::settings_requested);
    connect(close_button, &ImageButton::clicked, this, &LobbyFrame::close);
}

void LobbyFrame::add_page(QWidget* page) { stack->addWidget(page); }

void LobbyFrame::show_page(QWidget* page) {
    QWidget* current = stack->currentWidget();
    if (page == current) {
        return;
    }
    if (current != nullptr) {
        history.push_back(current);
    }
    stack->setCurrentWidget(page);
}

void LobbyFrame::go_back() {
    if (history.empty()) {
        return;
    }
    stack->setCurrentWidget(history.back());
    history.pop_back();
}

void LobbyFrame::reset_to(QWidget* page) {
    history.clear();
    stack->setCurrentWidget(page);
}

QWidget* LobbyFrame::current_page() const { return stack->currentWidget(); }

// protected methods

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

// private methods

void LobbyFrame::place_toolbar() {
    toolbar->adjustSize();
    toolbar->move(width() - toolbar->width() - TOOLBAR_MARGIN, TOOLBAR_MARGIN);
    toolbar->raise();
}
