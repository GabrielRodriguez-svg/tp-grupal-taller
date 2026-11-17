#ifndef CLIENT_CHARACTER_PAGE_H_
#define CLIENT_CHARACTER_PAGE_H_

#include <QString>

#include "lobby/model/appearance.h"
#include "lobby/pages/lobby_page.h"

class QLineEdit;
class OptionSelector;
class ColorSelector;
class CharacterPreview;
class CharacterRenderer;

class CharacterPage: public LobbyPage {
    Q_OBJECT

private:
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
    explicit CharacterPage(const CharacterRenderer& renderer, QWidget* parent = nullptr);
};

#endif  // CLIENT_CHARACTER_PAGE_H_
