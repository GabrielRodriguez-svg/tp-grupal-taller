#include "audio/audio_player.h"

#include <algorithm>
#include <string>

namespace {
constexpr const char* AUDIO_DIR = ASSETS_DIR "/audio/";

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
        click(std::string(AUDIO_DIR) + "click.wav") {
    set_music_volume(DEFAULT_MUSIC_VOLUME);
    set_effects_volume(DEFAULT_EFFECTS_VOLUME);
}

int AudioPlayer::to_sdl_volume(int percent) {
    const int clamped = std::clamp(percent, 0, MAX_PERCENT);
    return clamped * MIX_MAX_VOLUME / MAX_PERCENT;
}

void AudioPlayer::play_lobby_music() { mixer.PlayMusic(lobby_music, LOOP_FOREVER); }

void AudioPlayer::stop_music() { mixer.HaltMusic(); }

void AudioPlayer::play_click() { mixer.PlayChannel(FIRST_FREE_CHANNEL, click); }

void AudioPlayer::set_music_volume(int percent) { mixer.SetMusicVolume(to_sdl_volume(percent)); }

void AudioPlayer::set_effects_volume(int percent) {
    mixer.SetVolume(ALL_CHANNELS, to_sdl_volume(percent));
}
