#include "server/game/persistence/saved_game.h"

#include <stdexcept>

#include <gtest/gtest.h>

namespace {


SavedGame sample_game() {

    SavedPlayer farmer;
    farmer.name = "player 1";
    farmer.accessory = 1;
    farmer.hat = 2;
    farmer.hair = 3;
    farmer.hair_r = 4;
    farmer.hair_g = 5;
    farmer.hair_b = 6;
    farmer.shirt = 7;
    farmer.pants = 8;
    farmer.pants_r = 9;
    farmer.pants_g = 10;
    farmer.pants_b = 11;
    farmer.coins = 70000;  // no entra en 16 bits
    farmer.life = 90;
    farmer.max_life = 125;
    farmer.energy = 40;
    farmer.max_energy = 250;
    farmer.zone = 3;
    farmer.subzone = 1;
    farmer.x = 12.5f;
    farmer.y = 7.25f;
    farmer.slots = {SavedSlot{0, 1, 3, 0, 1}, SavedSlot{4, 2, 3, 4, 17}};

    SavedPlayer guest;
    guest.name = "player 2";

    SavedGame game;
    game.name = "mi granja";
    game.creator = "player 1";
    game.map_id = 2;
    game.day = 14;
    game.code = "ABCD";
    game.players = {farmer, guest};

    game.center.completed_sets = {1, 5};
    game.center.crops = {SavedDonation{0, 3}, SavedDonation{2, 1}};
    game.center.metals = {SavedDonation{1, 10}};
    game.center.animal_products = {SavedDonation{2, 7}};
    game.center.skeleton_rooms = {2, 4};
    game.center.donated_coins = 9500;

    return game;
}

}  // namespace

TEST(SavedGameJson, AGameSurvivesBeingWrittenAndReadBack) {
    auto original = sample_game();

    auto rebuilt = saved_game_from_json(saved_game_to_json(original));

    EXPECT_EQ(rebuilt, original);
}

TEST(SavedGameJson, TextThatIsNotJsonIsRejected) {
    EXPECT_THROW(saved_game_from_json("invalid game"), std::runtime_error);
}

TEST(SavedGameJson, AGameWithMissingFieldsIsRejected) {
    EXPECT_THROW(saved_game_from_json("{}"), std::runtime_error);
}
