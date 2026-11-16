#include "lobby/widgets/code_overlay.h"

#include <QEvent>
#include <QFrame>
#include <QKeyEvent>
#include <QLabel>
#include <QLineEdit>
#include <QMouseEvent>
#include <QPainter>
#include <QVBoxLayout>

#include "lobby/widgets/image_button.h"

namespace {
constexpr int PANEL_HEIGHT = 340;
constexpr int PANEL_WIDTH = 520;
constexpr int INPUT_BUTTON_SPACING = 20;
constexpr int BUTTON_WIDTH = 92;
constexpr int BUTTON_HEIGHT = 64;
constexpr int INPUT_WIDTH = 300;
constexpr int INPUT_HEIGHT = 52;
constexpr int TITLE_INPUT_SPACING = 24;
constexpr int DIM_ALPHA = 170;
constexpr int CODE_MAX_LENGTH = 32;
}  // namespace

CodeOverlay::CodeOverlay(QWidget* parent):
        QWidget(parent), panel(new QFrame(this)), code_input(new QLineEdit(panel)) {
    parent->installEventFilter(this);
    setGeometry(parent->rect());

    panel->setObjectName("lobbyPanel");
    panel->setFixedSize(PANEL_WIDTH, PANEL_HEIGHT);

    auto* outer = new QVBoxLayout(this);
    outer->addWidget(panel, 0, Qt::AlignCenter);

    auto* title = new QLabel("CÓDIGO", panel);
    title->setObjectName("pageTitle");
    title->setAlignment(Qt::AlignCenter);

    code_input->setFixedSize(INPUT_WIDTH, INPUT_HEIGHT);
    code_input->setMaxLength(CODE_MAX_LENGTH);
    code_input->setAlignment(Qt::AlignCenter);
    code_input->setPlaceholderText("Código de la partida");

    auto* ok_button = new ImageButton(":/button.png", "OK", panel);
    ok_button->setFixedSize(BUTTON_WIDTH, BUTTON_HEIGHT);

    auto* inner = new QVBoxLayout(panel);
    inner->addStretch();
    inner->addWidget(title, 0, Qt::AlignHCenter);
    inner->addSpacing(TITLE_INPUT_SPACING);
    inner->addWidget(code_input, 0, Qt::AlignHCenter);
    inner->addSpacing(INPUT_BUTTON_SPACING);
    inner->addWidget(ok_button, 0, Qt::AlignHCenter);
    inner->addStretch();

    connect(code_input, &QLineEdit::returnPressed, this, &CodeOverlay::submit);
    connect(ok_button, &QAbstractButton::clicked, this, &CodeOverlay::submit);

    hide();
}

void CodeOverlay::open() {
    setGeometry(parentWidget()->rect());
    code_input->clear();
    raise();
    show();
    code_input->setFocus();
}

void CodeOverlay::close_overlay() { hide(); }

void CodeOverlay::paintEvent(QPaintEvent* /*event*/) {
    QPainter painter(this);
    painter.fillRect(rect(), QColor(0, 0, 0, DIM_ALPHA));
}

void CodeOverlay::mousePressEvent(QMouseEvent* event) {
    if (!panel->geometry().contains(event->pos())) {
        close_overlay();
    }
}

void CodeOverlay::keyPressEvent(QKeyEvent* event) {
    if (event->key() == Qt::Key_Escape) {
        close_overlay();
        event->accept();
        return;
    }
    QWidget::keyPressEvent(event);
}

bool CodeOverlay::eventFilter(QObject* watched, QEvent* event) {
    if (watched == parentWidget() && event->type() == QEvent::Resize) {
        setGeometry(parentWidget()->rect());
    }
    return QWidget::eventFilter(watched, event);
}

void CodeOverlay::submit() {
    const QString code = code_input->text().trimmed();
    if (code.isEmpty()) {
        return;
    }
    emit code_submitted(code);
    close_overlay();
}
