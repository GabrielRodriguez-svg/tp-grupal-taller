#include <cstdint>
#include <map>
#include <memory>

#include <gtest/gtest.h>

#include "../../../common/constants.h"
#include "../../../common/protocol/game/direction.h"
#include "../../../common/protocol/inventory/decoration_type.h"
#include "../../../common/protocol/inventory/item_info.h"
#include "../../../common/protocol/inventory/item_type.h"
#include "../../../common/protocol/inventory/quality.h"
#include "../../../server/game/action_result_game.h"
#include "../../../server/game/entity/entity_id_generator.h"
#include "../../../server/game/entity/player/movement.h"
#include "../../../server/game/entity/player/wallet.h"
#include "../../../server/game/entity/position.h"
#include "../../../server/game/entity/rectangle.h"
#include "../../../server/game/game_clock.h"
#include "../../../server/game/inventory/chest.h"
#include "../../../server/game/inventory/item/item.h"
#include "../../../server/game/map/dimension.h"
#include "../../../server/game/map/tile_position.h"
#include "../../../server/game/placed_decoration.h"
#include "../../../server/game/random_generator.h"
#include "server/game/context.h"
#include "server/game/map/error/dimension_error.h"

namespace {

class TestItem: public Item {
public:
    ItemType get_type() const override { return ItemType::CROP; }

    ItemInfo get_info() const override {
        return ItemInfo{.item_type = static_cast<uint8_t>(ItemType::CROP),
                        .subtype = 1,
                        .quality = static_cast<uint8_t>(Quality::Base)};
    }

    Quality get_quality() const override { return Quality::Base; }

    ActionResultGame use(Context&) override { return ActionResultGame::OK; }

    std::unique_ptr<Item> clone() const override { return std::make_unique<TestItem>(); }
};

TEST(PositionTest, ConvertsCoordinatesToContainingTiles) {
    const Position position(2.9f, 4.1f);

    EXPECT_EQ(position.get_x_tile(), 2);
    EXPECT_EQ(position.get_y_tile(), 4);
}

TEST(PositionTest, ClampsNegativeCoordinatesToTileZero) {
    const Position position(-2.0f, -0.5f);

    EXPECT_EQ(position.get_x_tile(), 0);
    EXPECT_EQ(position.get_y_tile(), 0);
}

TEST(PositionTest, ComparesCoordinatesAndOrdersByXThenY) {
    const Position first(1.0f, 2.0f);
    const Position same(1.0f, 2.0f);
    const Position later_x(2.0f, 0.0f);
    const Position later_y(1.0f, 3.0f);

    EXPECT_EQ(first, same);
    EXPECT_LT(first, later_x);
    EXPECT_LT(first, later_y);
    EXPECT_FALSE(later_x < first);
}

TEST(MovementTest, MovesAlongRequestedDirection) {
    const Movement movement;
    const Position start(3.0f, 5.0f);

    EXPECT_EQ(movement.calculate_next_position(start, Direction::RIGHT, 2.0), Position(5.0f, 5.0f));
    EXPECT_EQ(movement.calculate_next_position(start, Direction::LEFT, 2.0), Position(1.0f, 5.0f));
    EXPECT_EQ(movement.calculate_next_position(start, Direction::DOWN, 2.0), Position(3.0f, 7.0f));
    EXPECT_EQ(movement.calculate_next_position(start, Direction::UP, 2.0), Position(3.0f, 3.0f));
}

TEST(MovementTest, DoesNotChangePositionForNoDirection) {
    const Movement movement;
    const Position start(3.0f, 5.0f);

    EXPECT_EQ(movement.calculate_next_position(start, Direction::NONE, 4.0), start);
}

TEST(EntityIDGeneratorTest, StartsAtOneAndTracksLastGeneratedId) {
    EntityIDGenerator generator;

    EXPECT_EQ(generator.last_used(), 0);
    EXPECT_EQ(generator.next(), 1);
    EXPECT_EQ(generator.next(), 2);
    EXPECT_EQ(generator.last_used(), 2);
}

TEST(EntityIDGeneratorTest, ContinuesAfterPreviouslyUsedId) {
    EntityIDGenerator generator(40);

    EXPECT_EQ(generator.next(), 41);
    EXPECT_EQ(generator.last_used(), 41);
}

TEST(TilePositionTest, ComparesAndOrdersCoordinates) {
    const TilePosition first(1, 2);
    const TilePosition same(1, 2);
    const TilePosition later_x(2, 0);
    const TilePosition later_y(1, 3);

    EXPECT_EQ(first, same);
    EXPECT_LT(first, later_x);
    EXPECT_LT(first, later_y);

    const std::map<TilePosition, int> positions{{later_x, 1}, {first, 2}};
    EXPECT_EQ(positions.begin()->first, first);
}

TEST(DimensionTest, ReturnsValidWidthAndHeight) {
    const Dimension dimension(15, 20);

    EXPECT_EQ(dimension.get_width(), 15);
    EXPECT_EQ(dimension.get_height(), 20);
}

TEST(DimensionTest, RejectsZeroWidthOrHeight) {
    EXPECT_THROW(
            {
                const Dimension dimension(0, 10);
                static_cast<void>(dimension);
            },
            InvalidDimensions);
    EXPECT_THROW(
            {
                const Dimension dimension(10, 0);
                static_cast<void>(dimension);
            },
            InvalidDimensions);
}

TEST(RectangleTest, DetectsOverlappingRectangles) {
    const Rectangle rectangle{.width = 2, .height = 2, .x = 0, .y = 0};
    const Rectangle overlapping{.width = 2, .height = 2, .x = 1, .y = 1};

    EXPECT_TRUE(rectangle.intersects(overlapping));
    EXPECT_TRUE(overlapping.intersects(rectangle));
}

TEST(RectangleTest, RectanglesTouchingAtAnEdgeDoNotIntersect) {
    const Rectangle rectangle{.width = 2, .height = 2, .x = 0, .y = 0};
    const Rectangle adjacent{.width = 2, .height = 2, .x = 2, .y = 0};

    EXPECT_FALSE(rectangle.intersects(adjacent));
    EXPECT_FALSE(adjacent.intersects(rectangle));
}

TEST(WalletTest, AddsAndDeductsAvailableMoney) {
    Wallet wallet(10);

    wallet.add_amount(5);
    EXPECT_EQ(wallet.get_amount(), 15);
    EXPECT_TRUE(wallet.deduct_amount(7));
    EXPECT_EQ(wallet.get_amount(), 8);
}

TEST(WalletTest, DoesNotDeductMoreThanTheBalance) {
    Wallet wallet(4);

    EXPECT_FALSE(wallet.deduct_amount(5));
    EXPECT_EQ(wallet.get_amount(), 4);
}

TEST(WalletTest, CannotDeductFromAnEmptyBalance) {
    Wallet wallet(NO_MONEY);

    EXPECT_FALSE(wallet.deduct_amount(1));
    EXPECT_EQ(wallet.get_amount(), NO_MONEY);
}

TEST(GameClockTest, AdvancesOneMinuteAfterConfiguredTicks) {
    GameClock clock(2);

    EXPECT_EQ(clock.day(), 1);
    EXPECT_EQ(clock.minutes_of_day(), 0);
    EXPECT_FALSE(clock.tick());
    EXPECT_EQ(clock.minutes_of_day(), 0);
    EXPECT_TRUE(clock.tick());
    EXPECT_EQ(clock.minutes_of_day(), 1);
}

TEST(GameClockTest, StopsAtDayEndAndStartsTheFollowingDay) {
    GameClock clock(1);
    for (int minute = 0; minute < DAY_LENGTH_MINUTES; ++minute) {
        clock.tick();
    }

    EXPECT_TRUE(clock.is_day_ended());
    EXPECT_EQ(clock.minutes_of_day(), DAY_LENGTH_MINUTES - 1);
    EXPECT_FALSE(clock.tick());

    clock.start_new_day();
    EXPECT_FALSE(clock.is_day_ended());
    EXPECT_EQ(clock.day(), 2);
    EXPECT_EQ(clock.minutes_of_day(), 0);
}

TEST(GameClockTest, DoesNotStartANewDayBeforeTheCurrentDayEnds) {
    GameClock clock(1);
    clock.tick();
    clock.start_new_day();

    EXPECT_EQ(clock.day(), 1);
    EXPECT_EQ(clock.minutes_of_day(), 1);
}

TEST(RandomGeneratorTest, ProducesValuesWithinTheInclusiveRange) {
    RandomGenerator generator;

    for (int attempt = 0; attempt < 100; ++attempt) {
        const auto value = generator.get_random_int(-2, 3);
        EXPECT_GE(value, -2);
        EXPECT_LE(value, 3);
    }
}

TEST(RandomGeneratorTest, ReturnsTheOnlyValueInASingleValueRange) {
    RandomGenerator generator;

    EXPECT_EQ(generator.get_random_int(7, 7), 7);
}

TEST(ChestTest, StartsWithTheConfiguredNumberOfEmptySlots) {
    const Chest chest;
    const auto slots = chest.list_slots();

    ASSERT_EQ(slots.size(), CHEST_SIZE);
    for (const auto& slot: slots) {
        EXPECT_EQ(slot.amount, 0);
        EXPECT_EQ(slot.info.item_type, static_cast<uint8_t>(ItemType::NONE));
    }
}

TEST(ChestTest, StoresAndReturnsAnItemFromASelectedSlot) {
    Chest chest;

    EXPECT_TRUE(chest.put_inside_item(std::make_unique<TestItem>(), 3, 5));
    EXPECT_TRUE(chest.put_inside_item(std::make_unique<TestItem>(), 3, 1));

    auto [item, amount] = chest.take_out_item(3, 2);
    ASSERT_NE(item, nullptr);
    EXPECT_EQ(item->get_type(), ItemType::CROP);
    EXPECT_EQ(amount, 2);
    EXPECT_EQ(chest.list_slots().at(3).amount, 4);
}

TEST(ChestTest, AddsItemsToTheFirstCompatibleSlot) {
    Chest chest;

    ASSERT_TRUE(chest.put_inside_item(std::make_unique<TestItem>(), 3));
    ASSERT_TRUE(chest.put_inside_item(std::make_unique<TestItem>(), 2));

    EXPECT_EQ(chest.list_slots().at(0).amount, 5);
}

TEST(PlacedDecorationTest, RetainsItsDecorationType) {
    const PlacedDecoration decoration(PlacedDecorationType::CHAIR);

    EXPECT_EQ(decoration.get_type(), PlacedDecorationType::CHAIR);
}

}  // namespace
