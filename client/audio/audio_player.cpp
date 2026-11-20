#include "audio/audio_player.h"

#include <QDir>
#include <QStandardPaths>
#include <algorithm>
#include <string>

namespace {
constexpr const char* AUDIO_DIR = ASSETS_DIR "/audio/";
constexpr const char* SETTINGS_FILE = "settings.ini";
constexpr const char* MUSIC_KEY = "audio/music_volume";
constexpr const char* EFFECTS_KEY = "audio/effects_volume";

constexpr int STEREO = 2;
constexpr int CHUNK_SIZE = 4096;
constexpr int MAX_PERCENT = 100;
constexpr int DEFAULT_MUSIC_VOLUME = 40;
constexpr int DEFAULT_EFFECTS_VOLUME = 70;
constexpr int ALL_CHANNELS = -1;
constexpr int FIRST_FREE_CHANNEL = -1;
constexpr int LOOP_FOREVER = -1;
}  // namespace

AudioPlayer::AudioPlayer():
        mixer(MIX_DEFAULT_FREQUENCY, MIX_DEFAULT_FORMAT, STEREO, CHUNK_SIZE),
        lobby_music(std::string(AUDIO_DIR) + "lobby_music.wav"),
        click(std::string(AUDIO_DIR) + "click.wav"),
        settings(settings_path(), QSettings::IniFormat),
        music_percent(std::clamp(settings.value(MUSIC_KEY, DEFAULT_MUSIC_VOLUME).toInt(), 0,
                                 MAX_PERCENT)),
        effects_percent(std::clamp(settings.value(EFFECTS_KEY, DEFAULT_EFFECTS_VOLUME).toInt(), 0,
                                   MAX_PERCENT)),
        muted(false) {
    apply_volumes();
}

void AudioPlayer::apply_volumes() {
    mixer.SetMusicVolume(muted ? 0 : to_sdl_volume(music_percent));
    mixer.SetVolume(ALL_CHANNELS, muted ? 0 : to_sdl_volume(effects_percent));
}

void AudioPlayer::set_music_volume(int percent) {
    music_percent = std::clamp(percent, 0, MAX_PERCENT);
    settings.setValue(MUSIC_KEY, music_percent);
    apply_volumes();
}

void AudioPlayer::set_effects_volume(int percent) {
    effects_percent = std::clamp(percent, 0, MAX_PERCENT);
    settings.setValue(EFFECTS_KEY, effects_percent);
    apply_volumes();
}

int AudioPlayer::music_volume() const { return music_percent; }

int AudioPlayer::effects_volume() const { return effects_percent; }

void AudioPlayer::set_muted(bool value) {
    muted = value;
    apply_volumes();
}

QString AudioPlayer::settings_path() {
    const QString dir = QStandardPaths::writableLocation(QStandardPaths::AppConfigLocation);
    QDir().mkpath(dir);
    return dir + "/" + SETTINGS_FILE;
}

int AudioPlayer::to_sdl_volume(int percent) {
    const int clamped = std::clamp(percent, 0, MAX_PERCENT);
    return clamped * MIX_MAX_VOLUME / MAX_PERCENT;
}

void AudioPlayer::play_lobby_music() { mixer.PlayMusic(lobby_music, LOOP_FOREVER); }

void AudioPlayer::stop_music() { mixer.HaltMusic(); }

void AudioPlayer::play_click() { mixer.PlayChannel(FIRST_FREE_CHANNEL, click); }
