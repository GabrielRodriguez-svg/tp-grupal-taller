#ifndef CLIENT_CHARACTER_PREVIEW_H_
#define CLIENT_CHARACTER_PREVIEW_H_

#include <QFrame>
#include <QPixmap>

#include "lobby/model/appearance.h"

class CharacterRenderer;

/*
    Vista previa del personaje en el lobby: dibuja el sprite sobre un fondo dentro de un marco.
*/
class CharacterPreview: public QFrame {
    Q_OBJECT

private:
    const CharacterRenderer& renderer;
    QPixmap background;
    QPixmap backdrop;
    QPixmap character;

    QRect inner_rect() const;
    void rebuild_backdrop();

public:
    explicit CharacterPreview(const CharacterRenderer& renderer, QWidget* parent = nullptr);

    void set_appearance(const Appearance& appearance);

protected:
    void paintEvent(QPaintEvent* event) override;
    void resizeEvent(QResizeEvent* event) override;
};

#endif  // CLIENT_CHARACTER_PREVIEW_H_
