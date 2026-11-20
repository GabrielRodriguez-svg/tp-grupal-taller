#include <gtest/gtest.h>

#include "../../../../server/game/day/day_cycle.h"


TEST(DayCycleUnconscious, AllUnconsciousWhenEveryPlayerIs) {
    DayCycle cycle;
    cycle.track_player("player1");
    cycle.set_unconscious("player1");

    EXPECT_TRUE(cycle.all_unconscious());
}

TEST(DayCycleUnconscious, NotAllUnconsciousWhileOneIsAwake) {
    DayCycle cycle;
    cycle.track_player("player1");
    cycle.track_player("player2");
    cycle.set_unconscious("player1");

    EXPECT_FALSE(cycle.all_unconscious());
}

TEST(DayCycleUnconscious, NobodyIsUnconsciousIfThereIsNoPlayers) {
    DayCycle cycle;

    EXPECT_FALSE(cycle.all_unconscious());
}

TEST(DayCycleUnconscious, AnUntrackedPlayerCannotBeMarkedUnconscious) {
    DayCycle cycle;
    cycle.track_player("player1");
    cycle.set_unconscious("untracked player");

    EXPECT_FALSE(cycle.all_unconscious());
}
