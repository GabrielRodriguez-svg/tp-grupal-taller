#include "lobby/pages/lobby_page.h"

#include <QFrame>
#include <QHBoxLayout>
#include <QLabel>
#include <QLineEdit>
#include <QPixmap>
#include <QVBoxLayout>

#include "lobby/widgets/image_button.h"

namespace {
constexpr int BACK_BUTTON_WIDTH = 80;
constexpr int BACK_BUTTON_HEIGHT = 42;
constexpr const char* BACK_BUTTON_PATH = ":/back_button.png";
constexpr int FOOTER_BUTTON_WIDTH = 140;
constexpr int FOOTER_BUTTON_HEIGHT = 46;
constexpr int MARGIN = 10;
constexpr int TOP_MARGIN = 56;
constexpr int PANEL_WIDTH = 720;
constexpr int PANEL_HEIGHT = 534;
constexpr int LOGO_WIDTH = 200;
constexpr int LOGO_TOP_SPACING = 10;
constexpr int FIELD_LABEL_SPACING = 4;
constexpr const char* LOGO_PATH = ":/logo.png";
}  // namespace

LobbyPage::LobbyPage(QWidget* parent): QWidget(parent) {
    QVBoxLayout* content = new QVBoxLayout(this);
    content->setContentsMargins(MARGIN, TOP_MARGIN, MARGIN, MARGIN);
}

QVBoxLayout* LobbyPage::build_panel(bool with_logo) {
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

void LobbyPage::add_field(QVBoxLayout* inner, const QString& text, QWidget* input, bool framed) {
    QLabel* label = new QLabel(text, inner->parentWidget());
    label->setFixedWidth(input->width());
    label->setAlignment(Qt::AlignCenter);
    if (framed) {
        label->setObjectName("framedLabel");
    }

    QVBoxLayout* field = new QVBoxLayout();
    field->setSpacing(FIELD_LABEL_SPACING);
    field->addWidget(label, 0, Qt::AlignHCenter);
    field->addWidget(input, 0, Qt::AlignHCenter);
    inner->addLayout(field);
}

QLabel* LobbyPage::create_title(const QString& text) {
    QLabel* title = new QLabel(text, this);
    title->setObjectName("pageTitle");
    title->setAlignment(Qt::AlignCenter);
    return title;
}

QLabel* LobbyPage::build_header(QVBoxLayout* inner, const QString& title_text,
                                QWidget* right_widget) {
    ImageButton* back_button = new ImageButton(BACK_BUTTON_PATH, "ATRÁS", inner->parentWidget());
    back_button->setFixedSize(BACK_BUTTON_WIDTH, BACK_BUTTON_HEIGHT);
    connect(back_button, &ImageButton::clicked, this, &LobbyPage::back_requested);

    QLabel* title = create_title(title_text);

    QGridLayout* header = new QGridLayout();
    header->setColumnStretch(0, 1);
    header->setColumnStretch(2, 1);
    header->addWidget(back_button, 0, 0, Qt::AlignLeft | Qt::AlignVCenter);
    header->addWidget(title, 0, 1, Qt::AlignCenter);
    if (right_widget != nullptr) {
        header->addWidget(right_widget, 0, 2, Qt::AlignRight | Qt::AlignVCenter);
    }
    inner->addLayout(header);
    return title;
}

void LobbyPage::add_footer_button(QVBoxLayout* inner, QWidget* button) {
    button->setFixedSize(FOOTER_BUTTON_WIDTH, FOOTER_BUTTON_HEIGHT);
    QHBoxLayout* footer = new QHBoxLayout();
    footer->addStretch();
    footer->addWidget(button);
    inner->addLayout(footer);
}
