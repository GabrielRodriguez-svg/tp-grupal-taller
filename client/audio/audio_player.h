#ifndef CLIENT_AUDIO_AUDIO_PLAYER_H_
#define CLIENT_AUDIO_AUDIO_PLAYER_H_

#include <SDL2pp/SDL2pp.hh>

class AudioPlayer {
private:
    SDL2pp::Mixer mixer;
    SDL2pp::Music lobby_music;
    SDL2pp::Chunk click;

    static int to_sdl_volume(int percent);

public:
    AudioPlayer();

    void play_lobby_music();
    void stop_music();
    void play_click();

    void set_music_volume(int percent);
    void set_effects_volume(int percent);

    AudioPlayer(const AudioPlayer&) = delete;
    AudioPlayer& operator=(const AudioPlayer&) = delete;
};

#endif  // CLIENT_AUDIO_AUDIO_PLAYER_H_
