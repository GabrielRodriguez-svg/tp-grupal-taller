#include "lobby/pages/lobby_window.h"

#include <QFrame>
#include <QLabel>
#include <QLineEdit>
#include <QPixmap>
#include <QVBoxLayout>

namespace {
constexpr int MARGIN = 30;
constexpr int PANEL_WIDTH = 860;
constexpr int PANEL_HEIGHT = 680;
constexpr int LOGO_WIDTH = 380;
constexpr int LOGO_TOP_SPACING = 40;
constexpr int FIELD_LABEL_SPACING = 4;
constexpr const char* LOGO_PATH = ":/logo.png";
}  // namespace

LobbyWindow::LobbyWindow(QWidget* parent): QWidget(parent) {
    QVBoxLayout* content = new QVBoxLayout(this);
    content->setContentsMargins(MARGIN, MARGIN, MARGIN, MARGIN);
}

QVBoxLayout* LobbyWindow::build_panel(bool with_logo) {
    QVBoxLayout* content = static_cast<QVBoxLayout*>(layout());

    QFrame* panel = new QFrame(this);
    panel->setObjectName("lobbyPanel");
    panel->setFixedSize(PANEL_WIDTH, PANEL_HEIGHT);

    QVBoxLayout* inner = new QVBoxLayout(panel);

    if (with_logo) {
        inner->addSpacing(LOGO_TOP_SPACING);
        QLabel* logo = new QLabel(panel);
        logo->setAlignment(Qt::AlignCenter);
        const QPixmap logo_pixmap(LOGO_PATH);
        if (logo_pixmap.isNull()) {
            logo->setText("Stardew Valley");
        } else {
            logo->setPixmap(logo_pixmap.scaledToWidth(LOGO_WIDTH, Qt::SmoothTransformation));
        }
        inner->addWidget(logo);
    }

    content->addStretch();
    content->addWidget(panel, 0, Qt::AlignHCenter);
    content->addStretch();

    return inner;
}

void LobbyWindow::add_field(QVBoxLayout* inner, const QString& text, QLineEdit* input,
                            bool framed) {
    QLabel* label = new QLabel(text, inner->parentWidget());
    label->setFixedWidth(input->width());
    if (framed) {
        label->setObjectName("framedLabel");
        label->setAlignment(Qt::AlignCenter);
    } else {
        label->setAlignment(Qt::AlignCenter | Qt::AlignVCenter);
    }

    QVBoxLayout* field = new QVBoxLayout();
    field->setSpacing(FIELD_LABEL_SPACING);
    field->addWidget(label, 0, Qt::AlignHCenter);
    field->addWidget(input, 0, Qt::AlignHCenter);
    inner->addLayout(field);
}

QLabel* LobbyWindow::create_title(const QString& text) {
    QLabel* title = new QLabel(text, this);
    title->setObjectName("pageTitle");
    title->setAlignment(Qt::AlignCenter);
    return title;
}
