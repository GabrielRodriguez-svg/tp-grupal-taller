#include <gtest/gtest.h>

#include "common/protocol/inventory/crop_type.h"
#include "common/protocol/inventory/item_type.h"
#include "common/protocol/inventory/quality.h"
#include "server/game/community_center.h"

namespace {

ItemInfo incredible_strawberry() {
    return ItemInfo{.item_type = static_cast<uint8_t>(ItemType::CROP),
                    .subtype = static_cast<uint8_t>(CropType::STRAWBERRY),
                    .quality = static_cast<uint8_t>(Quality::Incredible)};
}

CommunityCenter restored_from(const CommunityCenter& center) {
    CommunityCenter restored;
    restored.restore_progress(center.export_progress());
    return restored;
}

}  // namespace


TEST(CommunityCenterProgress, DonatedItemsAreRemembered) {
    CommunityCenter center;
    center.record_item_donation(incredible_strawberry(), 2);

    auto restored = restored_from(center);

    auto quote = restored.quote_item_donation(incredible_strawberry(), 5);
    ASSERT_TRUE(quote.has_value());
    EXPECT_EQ(quote->amount, 1);
}

TEST(CommunityCenterProgress, DonatedCoinsAreRemembered) {
    CommunityCenter center;
    center.record_coin_donation(4000);

    auto restored = restored_from(center);

    EXPECT_EQ(restored.remaining_coin_donation(), 6000u);
}

TEST(CommunityCenterProgress, ACompletedSetStaysCompleted) {
    CommunityCenter center;
    center.record_coin_donation(10000);
    ASSERT_TRUE(center.is_complete(SetType::MONEY_SET));

    auto restored = restored_from(center);

    EXPECT_TRUE(restored.is_complete(SetType::MONEY_SET));
    EXPECT_FALSE(restored.is_complete(SetType::CROP_SET));
}

TEST(CommunityCenterProgress, VisitedSkeletonRoomsAreRemembered) {
    CommunityCenter center;
    center.record_enemy_kill(EnemyType::SKELETON, 2, 1, 1);
    center.record_enemy_kill(EnemyType::SKELETON, 4, 2, 2);

    auto restored = restored_from(center);

    EXPECT_TRUE(restored.record_enemy_kill(EnemyType::SKELETON, 3, 3, 3));
    EXPECT_TRUE(restored.is_complete(SetType::FIGHT_SET));
}
