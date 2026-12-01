#include "server/game/persistence/save_store.h"

#include <filesystem>
#include <fstream>
#include <iterator>
#include <string>

#include <gtest/gtest.h>

namespace fs = std::filesystem;

namespace {

SavedGame small_game(const std::string& name, uint16_t day) {
    SavedGame game;
    game.name = name;
    game.creator = "ezequiel";
    game.map_id = 1;
    game.day = day;
    game.code = "ABCDE";
    return game;
}

}  // namespace


class SaveStoreTest: public ::testing::Test {
protected:
    fs::path folder;

    void SetUp() override {
        const auto* info = ::testing::UnitTest::GetInstance()->current_test_info();
        folder = fs::temp_directory_path() / (std::string("taller_saves_") + info->name());
        fs::remove_all(folder);
    }

    void TearDown() override { fs::remove_all(folder); }

    size_t files_in_folder() const {
        if (!fs::exists(folder)) {
            return 0;
        }
        return std::distance(fs::directory_iterator(folder), fs::directory_iterator{});
    }
};


TEST_F(SaveStoreTest, ASavedGameCanBeLoadedBack) {
    SaveStore store(folder);
    const auto original = small_game("mi granja", 7);

    store.save(3, original);

    const auto loaded = store.load_all();
    ASSERT_EQ(loaded.size(), 1u);
    ASSERT_TRUE(loaded.contains(3));
    EXPECT_EQ(loaded.at(3), original);
}

TEST_F(SaveStoreTest, SavingAgainReplacesThePreviousVersion) {
    SaveStore store(folder);
    store.save(1, small_game("mi granja", 7));

    store.save(1, small_game("mi granja", 8));

    const auto loaded = store.load_all();
    ASSERT_EQ(loaded.size(), 1u);
    EXPECT_EQ(loaded.at(1).day, 8);
}

TEST_F(SaveStoreTest, EachGameHasItsOwnFile) {
    SaveStore store(folder);

    store.save(1, small_game("primera", 2));
    store.save(2, small_game("segunda", 5));

    const auto loaded = store.load_all();
    ASSERT_EQ(loaded.size(), 2u);
    EXPECT_EQ(loaded.at(1).name, "primera");
    EXPECT_EQ(loaded.at(2).name, "segunda");
}

TEST_F(SaveStoreTest, ALackOfFolderMeansNoSavedGames) {
    SaveStore store(folder);

    EXPECT_TRUE(store.load_all().empty());
}

TEST_F(SaveStoreTest, OnlyTheSaveFilesAreLeftInTheFolder) {
    SaveStore store(folder);

    store.save(1, small_game("mi granja", 7));
    store.save(1, small_game("mi granja", 8));

    EXPECT_EQ(files_in_folder(), 1u);
}
