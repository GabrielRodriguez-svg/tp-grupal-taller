#ifndef __GAME_CLOCK_H__
#define __GAME_CLOCK_H__


#include <atomic>
#include <cstdint>


class GameClock {
private:
    std::atomic<uint64_t> total_ticks{0};
    std::atomic<uint64_t> ticks_in_minute{0};
    std::atomic<int> minute_of_day{0};
    std::atomic<int> current_day{1};
    const std::uint32_t ticks_per_game_minute;
    bool day_ended = false;

public:
    explicit GameClock(const uint32_t ticks_per_game_minute):
            ticks_per_game_minute(ticks_per_game_minute) {}

    int day() const;

    int minutes_of_day() const;

    bool tick();

    bool is_day_ended() const;

    void start_new_day();

    void end_day();

    // para retomar una partida guardada
    void restore_day(int day);

};

#endif  // __GAME_CLOCK_H__
