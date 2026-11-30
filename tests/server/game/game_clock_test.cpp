#include <gtest/gtest.h>

#include "server/game/game_clock.h"

TEST(GameClockRestore, ARestoredClockStartsAtTheSavedDay) {
    GameClock clock(1);

    clock.restore_day(5);

    EXPECT_EQ(clock.day(), 5);
    EXPECT_EQ(clock.minutes_of_day(), 0);
}

TEST(GameClockRestore, ARestoredClockIsNotEnded) {
    GameClock clock(1);
    clock.end_day();

    clock.restore_day(3);

    EXPECT_FALSE(clock.is_day_ended());
}
