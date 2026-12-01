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

constexpr int EFFECT_CHANNELS = 16;
constexpr int STEREO = 2;
constexpr int CHUNK_SIZE = 4096;
constexpr int MAX_PERCENT = 100;
constexpr int DEFAULT_MUSIC_VOLUME = 40;
constexpr int DEFAULT_EFFECTS_VOLUME = 70;
constexpr int ALL_CHANNELS = -1;
constexpr int FIRST_FREE_CHANNEL = -1;
constexpr int LOOP_FOREVER = -1;

struct TrackFile {
    Track track;
    const char* file;
};

struct SoundFile {
    Sound sound;
    const char* file;
};

constexpr std::array<TrackFile, 4> TRACK_FILES = {{{Track::LOBBY, "lobby_music.wav"},
                                                   {Track::FARM, "music/farm_theme.wav"},
                                                   {Track::VILLAGE, "music/village_theme.wav"},
                                                   {Track::DUNGEON, "music/dungeon_theme.wav"}}};

constexpr std::array<SoundFile, 22> SOUND_FILES = {{{Sound::STEP_GRASS_1, "sfx/step_grass_1.wav"},
                                                    {Sound::STEP_GRASS_2, "sfx/step_grass_2.wav"},
                                                    {Sound::STEP_STONE_1, "sfx/step_stone_1.wav"},
                                                    {Sound::STEP_STONE_2, "sfx/step_stone_2.wav"},
                                                    {Sound::WATER, "sfx/water.wav"},
                                                    {Sound::DIG, "sfx/dig.wav"},
                                                    {Sound::PICKAXE, "sfx/pickaxe.wav"},
                                                    {Sound::SWORD_SWING, "sfx/sword_swing.wav"},
                                                    {Sound::SWORD_HIT, "sfx/sword_hit.wav"},
                                                    {Sound::HURT, "sfx/hurt.wav"},
                                                    {Sound::PICKUP, "sfx/pickup.wav"},
                                                    {Sound::COIN, "sfx/coin.wav"},
                                                    {Sound::CHEST_OPEN, "sfx/chest_open.wav"},
                                                    {Sound::COW, "sfx/cow.wav"},
                                                    {Sound::CHICKEN, "sfx/chicken.wav"},
                                                    {Sound::DENIED, "sfx/error.wav"},
                                                    {Sound::DAY_END, "sfx/day_end.wav"},
                                                    {Sound::GIFT, "sfx/gift.wav"},
                                                    {Sound::PLANT_SEED, "sfx/plant_seed.wav"},
                                                    {Sound::HARVEST, "sfx/harvest.wav"},
                                                    {Sound::DEATH, "sfx/death.wav"},
                                                    {Sound::TRANSITION, "sfx/transition.wav"}}};
}  // namespace

AudioPlayer::AudioPlayer():
        mixer(MIX_DEFAULT_FREQUENCY, MIX_DEFAULT_FORMAT, STEREO, CHUNK_SIZE),
        tracks(),
        sounds(),
        click(std::string(AUDIO_DIR) + "click.wav"),
        settings(settings_path(), QSettings::IniFormat),
        music_percent(std::clamp(settings.value(MUSIC_KEY, DEFAULT_MUSIC_VOLUME).toInt(), 0,
                                 MAX_PERCENT)),
        effects_percent(std::clamp(settings.value(EFFECTS_KEY, DEFAULT_EFFECTS_VOLUME).toInt(), 0,
                                   MAX_PERCENT)),
        muted(false) {
    mixer.AllocateChannels(EFFECT_CHANNELS);
    load_tracks();
    load_sounds();
    apply_volumes();
}

void AudioPlayer::play_music(Track track) { mixer.PlayMusic(tracks.at(track), LOOP_FOREVER); }

void AudioPlayer::play_lobby_music() { play_music(Track::LOBBY); }

void AudioPlayer::stop_music() { mixer.HaltMusic(); }

void AudioPlayer::play(Sound sound) { play_chunk(sounds.at(sound)); }

void AudioPlayer::play_click() { play_chunk(click); }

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

// private methods

QString AudioPlayer::settings_path() {
    const QString dir = QStandardPaths::writableLocation(QStandardPaths::AppConfigLocation);
    QDir().mkpath(dir);
    return dir + "/" + SETTINGS_FILE;
}

int AudioPlayer::to_sdl_volume(int percent) {
    const int clamped = std::clamp(percent, 0, MAX_PERCENT);
    return clamped * MIX_MAX_VOLUME / MAX_PERCENT;
}

void AudioPlayer::load_tracks() {
    for (const auto& entry: TRACK_FILES) {
        tracks.emplace(entry.track, std::string(AUDIO_DIR) + entry.file);
    }
}

void AudioPlayer::load_sounds() {
    for (const auto& entry: SOUND_FILES) {
        sounds.emplace(entry.sound, std::string(AUDIO_DIR) + entry.file);
    }
}

void AudioPlayer::play_chunk(const SDL2pp::Chunk& chunk) {
    try {
        mixer.PlayChannel(FIRST_FREE_CHANNEL, chunk);
    } catch (const SDL2pp::Exception&) {}
}

void AudioPlayer::apply_volumes() {
    mixer.SetMusicVolume(muted ? 0 : to_sdl_volume(music_percent));
    mixer.SetVolume(ALL_CHANNELS, muted ? 0 : to_sdl_volume(effects_percent));
}
