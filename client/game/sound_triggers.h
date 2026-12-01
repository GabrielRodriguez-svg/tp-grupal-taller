#ifndef CLIENT_GAME_SOUND_TRIGGERS_H_
#define CLIENT_GAME_SOUND_TRIGGERS_H_

#include <cstdint>
#include <optional>

#include "audio/audio_player.h"
#include "common/entity/entity_state.h"
#include "game/game_state.h"

/*
    Decide cuándo suena cada sonido del juego.
*/
class SoundTriggers {
private:
    AudioPlayer& audio;
    std::optional<Track> last_track;
    std::optional<ZoneType> last_zone;
    EntityState last_state;
    uint32_t last_coins;
    int last_items;
    int last_produce;
    int last_seeds;
    bool chest_was_open;
    bool gift_was_pending;
    bool day_was_over;
    bool alternate_step;
    uint32_t next_step_at;
    uint32_t settled_at;

    static Track track_of(ZoneType zone);
    static bool is_stone(ZoneType zone);
    static std::optional<Sound> tool_sound(const GameState& state);
    static bool just_started(bool now, bool& before);
    bool is_settling() const;
    Sound step_sound(const GameState& state) const;
    void play_for_state(const GameState& state, EntityState now);
    void on_zone(const GameState& state);
    void on_own_state(const GameState& state);
    void on_steps(const GameState& state);
    void on_inventory(const GameState& state);
    void on_coins(const GameState& state);
    void on_windows(const GameState& state);

public:
    explicit SoundTriggers(AudioPlayer& audio);

    void update(const GameState& state);
    void on_action_denied();
    void on_entity_clicked(const GameState& state, EntityID entity);

    SoundTriggers(const SoundTriggers&) = delete;
    SoundTriggers& operator=(const SoundTriggers&) = delete;
};

#endif  // CLIENT_GAME_SOUND_TRIGGERS_H_
