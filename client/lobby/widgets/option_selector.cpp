#include "lobby/widgets/option_selector.h"

#include <QHBoxLayout>
#include <QLabel>

#include "lobby/widgets/image_button.h"

namespace {
constexpr int SELECTOR_TITLE_WIDTH = 170;
constexpr int SELECTOR_VALUE_WIDTH = 90;
constexpr int SELECTOR_ARROW_SIZE = 36;
constexpr int SELECTOR_SPACING = 6;
}  // namespace

OptionSelector::OptionSelector(const QString& title, int options_count, bool optional,
                               QWidget* parent):
        QWidget(parent),
        value_label(new QLabel(this)),
        prev_button(new ImageButton(":/left_arrow_button.png", "", this)),
        next_button(new ImageButton(":/right_arrow_button.png", "", this)),
        min_option(optional ? 0 : 1),
        max_option(options_count),
        current(min_option) {
    auto* title_label = new QLabel(title, this);
    title_label->setObjectName("selectorLabel");
    title_label->setFixedWidth(SELECTOR_TITLE_WIDTH);

    value_label->setObjectName("selectorLabel");
    value_label->setAlignment(Qt::AlignCenter);
    value_label->setFixedWidth(SELECTOR_VALUE_WIDTH);

    prev_button->setFixedSize(SELECTOR_ARROW_SIZE, SELECTOR_ARROW_SIZE);
    next_button->setFixedSize(SELECTOR_ARROW_SIZE, SELECTOR_ARROW_SIZE);

    auto* row = new QHBoxLayout(this);
    row->setContentsMargins(0, 0, 0, 0);
    row->setSpacing(SELECTOR_SPACING);
    row->addWidget(title_label);
    row->addWidget(prev_button);
    row->addWidget(value_label);
    row->addWidget(next_button);

    connect(prev_button, &QAbstractButton::clicked, this, [this]() { step(-1); });
    connect(next_button, &QAbstractButton::clicked, this, [this]() { step(+1); });

    refresh();
}

int OptionSelector::value() const { return current; }

void OptionSelector::step(int delta) {
    const int target = current + delta;
    if (target < min_option || target > max_option) {
        return;
    }
    current = target;
    refresh();
    emit value_changed(current);
}

void OptionSelector::refresh() {
    value_label->setText(current == 0 ? "Ninguno" : QString::number(current));
    prev_button->setEnabled(current > min_option);
    next_button->setEnabled(current < max_option);
}
