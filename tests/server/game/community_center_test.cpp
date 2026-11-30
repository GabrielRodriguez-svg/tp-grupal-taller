#include "server/game/community_center.h"

#include <cstdint>

#include <gtest/gtest.h>

#include "common/protocol/inventory/crop_type.h"
#include "common/protocol/inventory/item_info.h"
#include "common/protocol/inventory/item_type.h"
#include "common/protocol/inventory/quality.h"

TEST(CommunityCenterTest, CropDonationsRequireIncredibleQualityAndCapAtThree) {
    CommunityCenter center;
    const ItemInfo base_crop{.item_type = static_cast<uint8_t>(ItemType::CROP),
                             .subtype = static_cast<uint8_t>(CropType::STRAWBERRY),
                             .quality = static_cast<uint8_t>(Quality::Excellent)};
    EXPECT_FALSE(center.quote_item_donation(base_crop, 3));

    const ItemInfo eligible_crop{.item_type = static_cast<uint8_t>(ItemType::CROP),
                                 .subtype = static_cast<uint8_t>(CropType::STRAWBERRY),
                                 .quality = static_cast<uint8_t>(Quality::Incredible)};
    const auto quote = center.quote_item_donation(eligible_crop, 5);
    ASSERT_TRUE(quote);
    EXPECT_EQ(quote->amount, 3);
    EXPECT_TRUE(center.record_item_donation(eligible_crop, 3));
    EXPECT_FALSE(center.quote_item_donation(eligible_crop, 1));
}

TEST(CommunityCenterTest, FightSetAcceptsFourOrcsOnlyFromOneSpawnGroup) {
    CommunityCenter center;
    EXPECT_FALSE(center.record_enemy_kill(EnemyType::ORC, 1, 10, 1));
    EXPECT_FALSE(center.record_enemy_kill(EnemyType::ORC, 1, 11, 2));
    EXPECT_FALSE(center.record_enemy_kill(EnemyType::ORC, 1, 10, 3));
    EXPECT_FALSE(center.record_enemy_kill(EnemyType::ORC, 1, 10, 4));
    EXPECT_TRUE(center.record_enemy_kill(EnemyType::ORC, 1, 10, 5));
    EXPECT_TRUE(center.is_complete(SetType::FIGHT_SET));
}

TEST(CommunityCenterTest, FightSetAcceptsThreeConsecutiveSkeletonRooms) {
    CommunityCenter center;
    EXPECT_FALSE(center.record_enemy_kill(EnemyType::SKELETON, 2, 1, 1));
    EXPECT_FALSE(center.record_enemy_kill(EnemyType::SKELETON, 4, 2, 2));
    EXPECT_FALSE(center.is_complete(SetType::FIGHT_SET));
    EXPECT_TRUE(center.record_enemy_kill(EnemyType::SKELETON, 3, 3, 3));
    EXPECT_TRUE(center.is_complete(SetType::FIGHT_SET));
}

TEST(CommunityCenterTest, SkullSurvivalIsAnAlternativeFightSetCondition) {
    CommunityCenter center;
    EXPECT_TRUE(center.record_skull_survival());
    EXPECT_TRUE(center.is_complete(SetType::FIGHT_SET));
}
