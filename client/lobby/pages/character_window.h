#ifndef CLIENT_CHARACTER_WINDOW_H_
#define CLIENT_CHARACTER_WINDOW_H_

#include <QString>

#include "lobby/model/appearance.h"
#include "lobby/pages/lobby_window.h"

class QLabel;
class QLineEdit;
class OptionSelector;
class ColorSelector;
class CharacterPreview;

class CharacterWindow: public LobbyWindow {
    Q_OBJECT

public:
    enum Mode { NEW_GAME, JOIN_GAME };

private:
    QLabel* title;
    QLineEdit* name_input;
    OptionSelector* hair;
    OptionSelector* accessory;
    OptionSelector* hat;
    OptionSelector* pants;
    OptionSelector* shirt;
    ColorSelector* hair_color;
    ColorSelector* pants_color;
    CharacterPreview* preview;

    void confirm();
    Appearance current_appearance() const;
    void update_preview();

signals:
    void character_confirmed(const QString& name, const Appearance& appearance);

public:
    explicit CharacterWindow(QWidget* parent = nullptr);

    void set_mode(Mode mode);
};

#endif  // CLIENT_CHARACTER_WINDOW_H_
