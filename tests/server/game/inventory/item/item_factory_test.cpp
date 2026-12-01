#include "server/game/inventory/item/item_factory.h"

#include <gtest/gtest.h>

#include "common/protocol/inventory/crop_type.h"
#include "common/protocol/inventory/decoration_type.h"
#include "common/protocol/inventory/ore_type.h"
#include "common/protocol/inventory/product_type.h"
#include "common/protocol/inventory/seed_type.h"
#include "common/protocol/inventory/tool_type.h"

namespace {

ItemInfo info_of(ItemType type, uint8_t subtype, Quality quality = Quality::Base) {
    return ItemInfo{static_cast<uint8_t>(type), subtype, static_cast<uint8_t>(quality)};
}

// reconstruir un ítem tiene que devolver exactamente la misma descripción
void expect_same_info_after_rebuild(const ItemInfo& info) {
    auto item = make_item(info);
    ASSERT_NE(item, nullptr);
    auto rebuilt = item->get_info();
    EXPECT_EQ(rebuilt.item_type, info.item_type);
    EXPECT_EQ(rebuilt.subtype, info.subtype);
    EXPECT_EQ(rebuilt.quality, info.quality);
}

}  // namespace


TEST(ItemFactory, ACropKeepsItsTypeAndQuality) {
    expect_same_info_after_rebuild(
            info_of(ItemType::CROP, static_cast<uint8_t>(CropType::POTATO), Quality::Perfect));
}

TEST(ItemFactory, ASeedKeepsItsType) {
    expect_same_info_after_rebuild(
            info_of(ItemType::SEED, static_cast<uint8_t>(SeedType::PUMPKIN)));
}

TEST(ItemFactory, AnOreKeepsItsType) {
    expect_same_info_after_rebuild(info_of(ItemType::ORE, static_cast<uint8_t>(OreType::GOLD)));
}

TEST(ItemFactory, AnAnimalProductKeepsItsType) {
    expect_same_info_after_rebuild(
            info_of(ItemType::ANIMAL_PRODUCT, static_cast<uint8_t>(ProductType::EGG)));
}

TEST(ItemFactory, ADecorationKeepsItsType) {
    expect_same_info_after_rebuild(
            info_of(ItemType::DECORATION, static_cast<uint8_t>(ItemDecorationType::LAMP)));
}

TEST(ItemFactory, EveryToolIsRebuilt) {
    expect_same_info_after_rebuild(
            info_of(ItemType::TOOL, static_cast<uint8_t>(ToolType::PICKAXE)));
    expect_same_info_after_rebuild(info_of(ItemType::TOOL, static_cast<uint8_t>(ToolType::SHOVEL)));
    expect_same_info_after_rebuild(info_of(ItemType::TOOL, static_cast<uint8_t>(ToolType::SWORD)));
    expect_same_info_after_rebuild(
            info_of(ItemType::TOOL, static_cast<uint8_t>(ToolType::WATERING_CAN)));
}

TEST(ItemFactory, NothingOrAnInvalidSubtypeIsNotAnItem) {
    EXPECT_EQ(make_item(info_of(ItemType::NONE, 0)), nullptr);
    EXPECT_EQ(make_item(info_of(ItemType::TOOL, 99)), nullptr);
}
