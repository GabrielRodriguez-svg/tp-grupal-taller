#ifndef CLIENT_AUDIO_AUDIO_PLAYER_H_
#define CLIENT_AUDIO_AUDIO_PLAYER_H_

#include <QSettings>
#include <QString>
#include <array>
#include <map>

#include <SDL2pp/SDL2pp.hh>

enum class Sound {
    STEP_GRASS_1,
    STEP_GRASS_2,
    STEP_STONE_1,
    STEP_STONE_2,
    WATER,
    DIG,
    PICKAXE,
    SWORD_SWING,
    SWORD_HIT,
    HURT,
    PICKUP,
    COIN,
    CHEST_OPEN,
    COW,
    CHICKEN,
    DENIED,
    DAY_END,
    GIFT,
    PLANT_SEED,
    HARVEST,
    DEATH,
    TRANSITION
};

enum class Track { LOBBY, FARM, VILLAGE, DUNGEON };

/*
    Dueña del mezclador de SDL: carga la música y los efectos una sola vez y los reproduce
    respetando los volúmenes que el jugador eligió en el menú.
*/
class AudioPlayer {
private:
    SDL2pp::Mixer mixer;
    std::map<Track, SDL2pp::Music> tracks;
    std::map<Sound, SDL2pp::Chunk> sounds;
    SDL2pp::Chunk click;

    QSettings settings;

    int music_percent;
    int effects_percent;
    bool muted;

    static QString settings_path();
    static int to_sdl_volume(int percent);
    void load_tracks();
    void load_sounds();
    void play_chunk(const SDL2pp::Chunk& chunk);
    void apply_volumes();

public:
    AudioPlayer();

    void play_music(Track track);
    void play_lobby_music();
    void stop_music();
    void play(Sound sound);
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
