#ifndef CLIENT_AUDIO_AUDIO_PLAYER_H_
#define CLIENT_AUDIO_AUDIO_PLAYER_H_

#include <QSettings>
#include <QString>

#include <SDL2pp/SDL2pp.hh>

class AudioPlayer {
private:
    SDL2pp::Mixer mixer;
    SDL2pp::Music lobby_music;
    SDL2pp::Chunk click;

    QSettings settings;

    int music_percent;
    int effects_percent;
    bool muted;

    static QString settings_path();
    static int to_sdl_volume(int percent);
    void apply_volumes();

public:
    AudioPlayer();

    void play_lobby_music();
    void stop_music();
    void play_click();

    void set_music_volume(int percent);
    void set_effects_volume(int percent);

    int music_volume() const;
    int effects_volume() const;

    void set_muted(bool value);

    AudioPlayer(const AudioPlayer&) = delete;
    AudioPlayer& operator=(const AudioPlayer&) = delete;
};

#endif  // CLIENT_AUDIO_AUDIO_PLAYER_H_
