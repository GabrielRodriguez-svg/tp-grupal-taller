#include "game_clock.h"

#include "common/constants.h"

int GameClock::day() const { return current_day.load(); }

int GameClock::minutes_of_day() const { return minute_of_day.load(); }

bool GameClock::tick() {
    if (day_ended)
        return false;

    if (++ticks_in_minute < ticks_per_game_minute)
        return false;
    ticks_in_minute = 0;

    minute_of_day += 1;
    if (minute_of_day >= DAY_LENGTH_MINUTES) {
        minute_of_day = DAY_LENGTH_MINUTES - 1;
        day_ended = true;
    }

    return true;
}

bool GameClock::is_day_ended() const { return day_ended; }

void GameClock::start_new_day() {
    if (is_day_ended()) {
        minute_of_day = 0;
        current_day += 1;
        day_ended = false;
    }
}

void GameClock::end_day() { day_ended = true; }

void GameClock::restore_day(int day) {
    current_day = day;
    minute_of_day = 0;
    ticks_in_minute = 0;
    day_ended = false;
}
