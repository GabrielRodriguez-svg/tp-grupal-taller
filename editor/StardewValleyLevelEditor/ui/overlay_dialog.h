#ifndef OVERLAY_DIALOG_H
#define OVERLAY_DIALOG_H

#include <QDialog>
#include <QLayout>
#include <QWidget>

// Turns a dialog into an overlay of the window of its parent, with `card` (the visible part) in
// the middle
inline void coverParentWindow(QDialog& dialog, QWidget& card) {
    dialog.setWindowFlags(Qt::Dialog | Qt::FramelessWindowHint);
    dialog.setAttribute(Qt::WA_TranslucentBackground);
    // In code because Designer drops the item alignment when it saves the .ui (without it the
    // layout stretches the card over the whole window)
    card.parentWidget()->layout()->setAlignment(&card, Qt::AlignCenter);

    const QWidget* parent = dialog.parentWidget();
    if (parent && parent->window()->isVisible()) {
        dialog.setGeometry(parent->window()->geometry());
    } else {
        dialog.adjustSize();
    }
}

#endif  // OVERLAY_DIALOG_H
