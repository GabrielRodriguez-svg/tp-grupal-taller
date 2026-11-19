#ifndef CLIENT_SETTINGS_PAGE_H_
#define CLIENT_SETTINGS_PAGE_H_

#include "lobby/pages/lobby_page.h"

class QSlider;

class SettingsPage: public LobbyPage {
    Q_OBJECT

private:
    QSlider* music_slider;
    QSlider* effects_slider;

    QWidget* build_volume_row(QSlider* slider);

public:
    explicit SettingsPage(QWidget* parent = nullptr);

    void set_volumes(int music_percent, int effects_percent);

signals:
    void music_volume_changed(int percent);
    void effects_volume_changed(int percent);
    void effects_volume_released();
};

#endif  // CLIENT_SETTINGS_PAGE_H_
