#include "join_game_window.h"

#include <QLineEdit>
#include <QVBoxLayout>

#include "image_button.h"

namespace {
constexpr int PANEL_WIDTH = 560;
constexpr int PANEL_HEIGHT = 460;
constexpr int FIELD_WIDTH = 240;
constexpr int INPUT_HEIGHT = 40;
constexpr int BUTTON_HEIGHT = 64;
constexpr int LOGO_FORM_SPACING = 16;
constexpr int FORM_SPACING = 10;
constexpr int BUTTON_TOP_SPACING = 14;
constexpr int BACK_WIDTH = 110;
constexpr int BACK_HEIGHT = 40;
constexpr int BACK_MARGIN = 16;
}  // namespace

JoinGameWindow::JoinGameWindow(QWidget* parent):
        LobbyWindow(parent),
        code_input(new QLineEdit(this)),
        join_button(new ImageButton(":/button.png", "UNIRSE", this)) {
    setWindowTitle("Unirse con código");

    QVBoxLayout* inner = build_panel(PANEL_WIDTH, PANEL_HEIGHT);
    add_back_button();

    code_input->setFixedSize(FIELD_WIDTH, INPUT_HEIGHT);
    code_input->setAlignment(Qt::AlignCenter);
    join_button->setFixedSize(FIELD_WIDTH, BUTTON_HEIGHT);

    inner->addSpacing(LOGO_FORM_SPACING);
    inner->addStretch();
    add_field(inner, "CODIGO", code_input);
    inner->addSpacing(BUTTON_TOP_SPACING);
    inner->addWidget(join_button, 0, Qt::AlignHCenter);

    connect(join_button, &ImageButton::clicked, this,
            [this]() { emit code_submitted(code_input->text()); });
}

void JoinGameWindow::clear() { code_input->clear(); }
