#include "../../../../server/game/day/day_cycle.h"

#include <gtest/gtest.h>

#include "../../../../common/constants.h"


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


/********/


TEST(DayCycleEnd, DayDoesNotEndBeforeTwoAmIfSomeoneIsAwake) {
    DayCycle cycle;
    cycle.track_player("player1");

    EXPECT_FALSE(cycle.day_over(DAY_LENGTH_MINUTES - 1));
}

TEST(DayCycleEnd, DayEndsAtTwoAm) {
    DayCycle cycle;
    cycle.track_player("player1");

    EXPECT_TRUE(cycle.day_over(DAY_LENGTH_MINUTES));
}

TEST(DayCycleEnd, DayEndsEarlyIfEveryPlayerIsUnconscious) {
    DayCycle cycle;
    cycle.track_player("player1");
    cycle.track_player("player2");
    cycle.set_unconscious("player1");
    cycle.set_unconscious("player2");

    EXPECT_TRUE(cycle.day_over(100));
}

TEST(DayCycleEnd, DayDoesNotEndEarlyIfOnlySomePlayersAreUnconscious) {
    DayCycle cycle;
    cycle.track_player("player1");
    cycle.track_player("player2");
    cycle.set_unconscious("player1");

    EXPECT_FALSE(cycle.day_over(100));
}

TEST(DayCycleEnd, DayStaysOverAfterTwoAm) {
    DayCycle cycle;
    cycle.track_player("player1");

    EXPECT_TRUE(cycle.day_over(DAY_LENGTH_MINUTES + 1));
}


/********/


TEST(DayCycleOk, AllPlayersOkWhenTheyAllGaveAnOK) {
    DayCycle cycle;
    cycle.track_player("player1");
    cycle.track_player("player2");
    cycle.give_ok("player1");
    cycle.give_ok("player2");

    EXPECT_TRUE(cycle.all_ok());
}

TEST(DayCycleOk, NotAllPlayersOkIfOnePlayerHasNotGivenIt) {
    DayCycle cycle;
    cycle.track_player("player1");
    cycle.track_player("player2");
    cycle.give_ok("player1");

    EXPECT_FALSE(cycle.all_ok());
}

TEST(DayCycleOk, NobodyGaveOkIfThereAreNoPlayers) {
    DayCycle cycle;

    EXPECT_FALSE(cycle.all_ok());
}

TEST(DayCycleOk, AnUntrackedPlayerCannotGiveOk) {
    DayCycle cycle;
    cycle.track_player("player1");
    cycle.give_ok("ghost");

    EXPECT_FALSE(cycle.all_ok());
}


/********/


TEST(DayCycleUntrack, AnUntrackedPlayerDoesntBlockTheOk) {
    DayCycle cycle;
    cycle.track_player("player1");
    cycle.track_player("player2");
    cycle.give_ok("player1");
    cycle.untrack_player("player2");

    EXPECT_TRUE(cycle.all_ok());
}

TEST(DayCycleUntrack, ALeavingPlayerNoLongerBlocksTheEndOfTheDay) {
    DayCycle cycle;
    cycle.track_player("player1");
    cycle.track_player("player2");
    cycle.set_unconscious("player1");
    cycle.untrack_player("player2");

    EXPECT_TRUE(cycle.all_unconscious());
}

TEST(DayCycleUntrack, ARejoiningPlayerStartsClean) {
    DayCycle cycle;
    cycle.track_player("player1");
    cycle.set_unconscious("player1");
    cycle.give_ok("player1");
    cycle.untrack_player("player1");
    cycle.track_player("player1");

    EXPECT_FALSE(cycle.all_unconscious());
    EXPECT_FALSE(cycle.all_ok());
}

TEST(DayCycleUntrack, UntrackingAnUnknownPlayerDoesNothing) {
    DayCycle cycle;
    cycle.track_player("player1");
    cycle.untrack_player("ghost");

    cycle.give_ok("player1");
    EXPECT_TRUE(cycle.all_ok());
}


/********/

TEST(DayCycleWakeUp, AConsciousPlayerInBedSleptInBed) {
    DayCycle cycle;
    cycle.track_player("player1");
    cycle.set_in_bed("player1", true);

    EXPECT_TRUE(cycle.slept_in_bed("player1"));
}

TEST(DayCycleWakeUp, APlayerOutOfBedDidNotSleepInBed) {
    DayCycle cycle;
    cycle.track_player("player1");

    EXPECT_FALSE(cycle.slept_in_bed("player1"));
}

TEST(DayCycleWakeUp, AnUnconsciousPlayerDidNotSleepInBedEvenIfInBed) {
    DayCycle cycle;
    cycle.track_player("player1");
    cycle.set_in_bed("player1", true);
    cycle.set_unconscious("player1");

    EXPECT_FALSE(cycle.slept_in_bed("player1"));
}

TEST(DayCycleWakeUp, LeavingTheBedMeansNotSleepingInBed) {
    DayCycle cycle;
    cycle.track_player("player1");
    cycle.set_in_bed("player1", true);
    cycle.set_in_bed("player1", false);

    EXPECT_FALSE(cycle.slept_in_bed("player1"));
}

TEST(DayCycleWakeUp, AnUntrackedPlayerDidNotSleepInBed) {
    DayCycle cycle;
    cycle.set_in_bed("ghost", true);

    EXPECT_FALSE(cycle.slept_in_bed("ghost"));
}

TEST(DayCycleUntrack, ARejoiningPlayerIsNotInBed) {
    DayCycle cycle;
    cycle.track_player("player1");
    cycle.set_in_bed("player1", true);
    cycle.untrack_player("player1");
    cycle.track_player("player1");

    EXPECT_FALSE(cycle.slept_in_bed("player1"));
}


/********/


TEST(DayCycleNewDay, NobodyIsUnconsciousInANewDay) {
    DayCycle cycle;
    cycle.track_player("player1");
    cycle.set_unconscious("player1");
    cycle.start_new_day();
    
    EXPECT_FALSE(cycle.all_unconscious());
}

TEST(DayCycleNewDay, NobodyHasGivenOkInANewDay) {
    DayCycle cycle;
    cycle.track_player("player1");
    cycle.give_ok("player1");
    cycle.start_new_day();

    EXPECT_FALSE(cycle.all_ok());
}

TEST(DayCycleNewDay, NobodyIsInBedInANewDay) {
    DayCycle cycle;
    cycle.track_player("player1");
    cycle.set_in_bed("player1", true);
    cycle.start_new_day();
    
    EXPECT_FALSE(cycle.slept_in_bed("player1"));
}

TEST(DayCycleNewDay, PlayersKeepBeingTrackedInANewDay) {
    DayCycle cycle;
    cycle.track_player("player1");
    cycle.give_ok("player1");
    cycle.start_new_day();
    cycle.give_ok("player1");
    
    EXPECT_TRUE(cycle.all_ok());
}


/********/


TEST(DayCycleProgress, CountsTheTrackedPlayers) {
    DayCycle cycle;
    EXPECT_EQ(cycle.tracked_count(), 0);

    cycle.track_player("player1");
    cycle.track_player("player2");

    EXPECT_EQ(cycle.tracked_count(), 2);
}

TEST(DayCycleProgress, CountsTheOksGiven) {
    DayCycle cycle;
    cycle.track_player("player1");
    cycle.track_player("player2");

    cycle.give_ok("player1");

    EXPECT_EQ(cycle.ok_count(), 1);
}

TEST(DayCycleProgress, GivingOkTwiceCountsOnce) {
    DayCycle cycle;
    cycle.track_player("player1");

    cycle.give_ok("player1");
    cycle.give_ok("player1");

    EXPECT_EQ(cycle.ok_count(), 1);
}

TEST(DayCycleProgress, AnUntrackedPlayerNoLongerCountsItsOk) {
    DayCycle cycle;
    cycle.track_player("player1");
    cycle.track_player("player2");
    cycle.give_ok("player2");

    cycle.untrack_player("player2");

    EXPECT_EQ(cycle.ok_count(), 0);
}
