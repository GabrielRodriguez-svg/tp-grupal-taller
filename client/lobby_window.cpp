#include "lobby_window.h"

#include <QFrame>
#include <QLabel>
#include <QLineEdit>
#include <QPixmap>
#include <QVBoxLayout>

#include "image_button.h"

namespace {
constexpr int MARGIN = 30;
constexpr int LOGO_WIDTH = 380;
constexpr int FIELD_LABEL_SPACING = 4;
constexpr const char* LOGO_PATH = ":/logo.png";
constexpr const char* BACK_SPRITE_PATH = ":/back_button.png";
constexpr int BACK_WIDTH = 100;
constexpr int BACK_HEIGHT = 40;
constexpr int BACK_MARGIN = 16;
}  // namespace

LobbyWindow::LobbyWindow(QWidget* parent): QWidget(parent) {
    QVBoxLayout* content = new QVBoxLayout(this);
    content->setContentsMargins(MARGIN, MARGIN, MARGIN, MARGIN);
}

QVBoxLayout* LobbyWindow::build_panel(int width, int height, bool with_logo) {
    QVBoxLayout* content = static_cast<QVBoxLayout*>(layout());
    QFrame* panel = new QFrame(this);
    panel->setObjectName("lobbyPanel");
    panel->setFixedSize(width, height);

    QVBoxLayout* inner = new QVBoxLayout(panel);

    if (with_logo) {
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

void LobbyWindow::add_field(QVBoxLayout* inner, const QString& text, QLineEdit* input) {
    QLabel* label = new QLabel(text, inner->parentWidget());
    label->setFixedWidth(input->width());
    label->setAlignment(Qt::AlignCenter | Qt::AlignVCenter);

    QVBoxLayout* field = new QVBoxLayout();
    field->setSpacing(FIELD_LABEL_SPACING);
    field->addWidget(label, 0, Qt::AlignHCenter);
    field->addWidget(input, 0, Qt::AlignHCenter);
    inner->addLayout(field);
}

void LobbyWindow::add_back_button() {
    ImageButton* back = new ImageButton(BACK_SPRITE_PATH, "VOLVER", this);
    back->setFixedSize(BACK_WIDTH, BACK_HEIGHT);
    back->move(BACK_MARGIN, BACK_MARGIN);
    back->raise();
    connect(back, &ImageButton::clicked, this, &LobbyWindow::back_requested);
}
