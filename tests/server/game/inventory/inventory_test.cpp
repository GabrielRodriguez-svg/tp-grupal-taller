#include "../../../../server/game/inventory/inventory.h"

#include <cstddef>
#include <cstdint>
#include <map>
#include <memory>
#include <utility>
#include <vector>

#include "../../../../common/protocol/inventory/crop_type.h"
#include "../../../../common/protocol/inventory/item_type.h"
#include "../../../../common/protocol/inventory/tool_type.h"
#include "../../../../server/game/action_result_game.h"
#include "../../../../server/game/entity/entity_id_generator.h"
#include "../../../../server/game/entity/player/appearance.h"
#include "../../../../server/game/entity/player/player.h"
#include "../../../../server/game/entity/player/vitals.h"
#include "../../../../server/game/entity/position.h"
#include "../../../../server/game/game_clock.h"
#include "../../../../server/game/inventory/item/item.h"
#include "../../../../server/game/map/game_map.h"
#include "../../../../server/game/map/runtime/runtime_map.h"
#include "../../../../server/game/random_generator.h"
#include "../../../../server/game/world.h"
#include "common/constants.h"
#include "common/entity/entity_state.h"
#include "common/map/zone_type.h"
#include "common/protocol/game/direction.h"
#include "common/protocol/inventory/quality.h"
#include "common/protocol/lobby/appearance_ids.h"
#include "common/protocol/lobby/color.h"
#include "gmock/gmock.h"
#include "gtest/gtest.h"
#include "item/fake_item.h"
#include "item/mock_item.h"
#include "server/game/context.h"
#include "server/game/inventory/inventory_status.h"
#include "server/game/map/runtime/runtime_subzone.h"
#include "server/game/map/runtime/runtime_zone.h"
#include "server/game/map/tile_position.h"
#include "server/game/map/zone_location.h"

using ::testing::_;
using ::testing::Return;

namespace {

// tamanio del inventario del jugador
// si funciona con tamanio 9, funciona con otros tamanios
constexpr uint32_t default_size_for_inventory = 9;

/*
Creamos fixture para cada test con un inventario vacio
*/
class InventoryTest: public ::testing::Test {
protected:
    Inventory inventory;

    InventoryTest(): inventory(default_size_for_inventory) {}
};

constexpr Quality quality_base = Quality::Base;
constexpr Quality queality_good = Quality::Good;

constexpr ToolType pickaxe = ToolType::PICKAXE;
constexpr ToolType shovel = ToolType::SHOVEL;
constexpr CropType strawberry = CropType::STRAWBERRY;
constexpr CropType potato = CropType::POTATO;

/*
    Crea puntero a items falsos
*/
std::unique_ptr<Item> tool(ToolType subtype = pickaxe) {
    return std::make_unique<FakeItem>(ItemType::TOOL, static_cast<uint8_t>(subtype));
}

std::unique_ptr<Item> crop(CropType subtype = strawberry, Quality quality = Quality::Base) {
    return std::make_unique<FakeItem>(ItemType::CROP, static_cast<uint8_t>(subtype), quality);
}

// retorna la cantidad del item en el idx del inventario
uint8_t amount_at(const Inventory& inv, size_t idx) { return inv.list_items().at(idx).amount; }

// retorna el tipo de item que se encuentra en el idx del invetario
ItemType type_at(const Inventory& inv, size_t idx) {
    return static_cast<ItemType>(inv.list_items().at(idx).info.item_type);
}

// retorna true o false dependiendo si el inventario está vacío
bool is_empty(const Inventory& inv, size_t idx) {
    return type_at(inv, idx) == ItemType::NONE && amount_at(inv, idx) == NO_AMOUNT;
}

struct InventoryUseContext {
    GameMap game_map{0, "test", {}};
    RuntimeMap runtime_map{[] {
        std::map<SubzoneID, RuntimeSubzone> subzones;
        subzones.emplace(0, RuntimeSubzone(0, {}));

        std::map<ZoneType, RuntimeZone> zones;
        zones.emplace(ZoneType::VILLAGE, RuntimeZone(ZoneType::VILLAGE, std::move(subzones)));
        return RuntimeMap(std::move(zones));
    }()};
    GameClock clock{1};
    RandomGenerator random_generator;
    EntityIDGenerator id_generator;
    World world{game_map, std::move(runtime_map), clock, random_generator, id_generator};
    Player player{ZoneLocation{.zone = ZoneType::HOUSE, .subzone = 0},
                  1,
                  Position(0, 0),
                  Direction::NONE,
                  EntityState::IDLE,
                  Appearance(AccessoryID::None, HatID::None, HairID::None, Color{0, 0, 0},
                             ShirtID::None, PantsID::None, Color{0, 0, 0}),
                  "mockito",
                  0,
                  Inventory{},
                  Vitals(100, 100)};
    TilePosition tile_target{0, 0};
    Context context{player, world, tile_target};
};

namespace Add {
namespace WithoutIndex {
/*
    Validaciones (que sea un puntero de item válido y la cantidad mayor a 0)
*/
TEST_F(InventoryTest, AddingZeroUnitsIsRejected) {
    EXPECT_EQ(inventory.add_item(crop(), NO_AMOUNT), InventoryResponse::INVALID_AMOUNT);
    EXPECT_TRUE(is_empty(inventory, 0));
}

TEST_F(InventoryTest, AddingANullItemIsRejected) {
    EXPECT_EQ(inventory.add_item(nullptr, ONE_UNIT), InventoryResponse::INVALID_ITEM);
}

/*
    item Herramientas
*/

TEST_F(InventoryTest, AddingAToolUsesTheFirstEmptySlot) {
    EXPECT_EQ(inventory.add_item(tool(pickaxe), ONE_UNIT), InventoryResponse::OK);

    EXPECT_EQ(type_at(inventory, 0), ItemType::TOOL);
    EXPECT_EQ(amount_at(inventory, 0), ONE_UNIT);
    EXPECT_TRUE(is_empty(inventory, 1));
}

TEST_F(InventoryTest, AddingTheSameToolTwiceIsRejected) {
    ASSERT_EQ(inventory.add_item(tool(pickaxe), ONE_UNIT), InventoryResponse::OK);

    EXPECT_EQ(inventory.add_item(tool(pickaxe), ONE_UNIT), InventoryResponse::REPEATED_TOOL);
    EXPECT_TRUE(is_empty(inventory, 1));  // no ocupo ningún slot mas
}

TEST_F(InventoryTest, DifferentToolsGoToDifferentSlots) {
    EXPECT_EQ(inventory.add_item(tool(pickaxe), ONE_UNIT), InventoryResponse::OK);
    EXPECT_EQ(inventory.add_item(tool(shovel), ONE_UNIT), InventoryResponse::OK);

    EXPECT_EQ(amount_at(inventory, 0), ONE_UNIT);
    EXPECT_EQ(amount_at(inventory, 1), ONE_UNIT);
}

TEST_F(InventoryTest, AddingAToolToAFullInventoryFails) {
    Inventory small(2);  // inventario chico para llenarlo facil
    ASSERT_EQ(small.add_item(tool(pickaxe), 1), InventoryResponse::OK);
    ASSERT_EQ(small.add_item(tool(shovel), 1), InventoryResponse::OK);

    EXPECT_EQ(small.add_item(tool(ToolType::SWORD), 1), InventoryResponse::FULL_INVENTORY);
}

/*
    stack de items en el mismo o distinto slot
*/

TEST_F(InventoryTest, SameItemStacksInTheSameSlot) {
    ASSERT_EQ(inventory.add_item(crop(), 10), InventoryResponse::OK);
    ASSERT_EQ(inventory.add_item(crop(), 5), InventoryResponse::OK);

    EXPECT_EQ(amount_at(inventory, 0), 15);
    EXPECT_TRUE(is_empty(inventory, 1));
}
TEST_F(InventoryTest, StackReachingExactlyTheMaximumDoesNotUseAnotherSlot) {
    ASSERT_EQ(inventory.add_item(crop(), 30), InventoryResponse::OK);
    ASSERT_EQ(inventory.add_item(crop(), 20), InventoryResponse::OK);

    EXPECT_EQ(amount_at(inventory, 0), 50);
    EXPECT_TRUE(is_empty(inventory, 1));
}
TEST_F(InventoryTest, OverflowGoesToTheNextSlot) {
    ASSERT_EQ(inventory.add_item(crop(), 40), InventoryResponse::OK);
    ASSERT_EQ(inventory.add_item(crop(), 20), InventoryResponse::OK);

    EXPECT_EQ(amount_at(inventory, 0), 50);
    EXPECT_EQ(amount_at(inventory, 1), 10);
}
TEST_F(InventoryTest, PartialStackIsFilledBeforeUsingEmptySlots) {
    ASSERT_EQ(inventory.add_item(crop(), 40), InventoryResponse::OK);
    ASSERT_EQ(inventory.add_item(crop(), 70), InventoryResponse::OK);

    EXPECT_EQ(amount_at(inventory, 0), 50);
    EXPECT_EQ(amount_at(inventory, 1), 50);
    EXPECT_EQ(amount_at(inventory, 2), 10);
    EXPECT_TRUE(is_empty(inventory, 3));
}
TEST_F(InventoryTest, AFullStackIsSkippedAndTheItemGoesToAnEmptySlot) {
    ASSERT_EQ(inventory.add_item(crop(), 50), InventoryResponse::OK);
    ASSERT_EQ(inventory.add_item(crop(), 5), InventoryResponse::OK);

    EXPECT_EQ(amount_at(inventory, 0), 50);
    EXPECT_EQ(amount_at(inventory, 1), 5);
}
TEST_F(InventoryTest, MoreThanOneStackAtOnceSplitsAcrossSlots) {
    ASSERT_EQ(inventory.add_item(crop(), 120), InventoryResponse::OK);

    EXPECT_EQ(amount_at(inventory, 0), 50);
    EXPECT_EQ(amount_at(inventory, 1), 50);
    EXPECT_EQ(amount_at(inventory, 2), 20);
    EXPECT_TRUE(is_empty(inventory, 3));
}
TEST_F(InventoryTest, ExactlyEnoughSlotsForAllTheStacksSucceeds) {
    Inventory three(3);  // 150 unidades necesitan justo 3 slots vacíos
    EXPECT_EQ(three.add_item(crop(), 150), InventoryResponse::OK);

    EXPECT_EQ(amount_at(three, 0), 50);
    EXPECT_EQ(amount_at(three, 1), 50);
    EXPECT_EQ(amount_at(three, 2), 50);
}
TEST_F(InventoryTest, NotEnoughSlotsFailsAndLeavesTheInventoryUntouched) {
    Inventory two(2);  // 150 unidades necesitan 3 slots vacíos, con 2 no entra
    EXPECT_EQ(two.add_item(crop(), 150), InventoryResponse::FULL_INVENTORY);

    EXPECT_TRUE(is_empty(two, 0));  // no queda nada a medias, se debe reinterar con menos cantidad
    EXPECT_TRUE(is_empty(two, 1));
}
TEST_F(InventoryTest, NotEnoughSlotsWithAnExistingPileLeavesItUntouched) {
    Inventory two(2);
    // primero se agrega correctamente
    ASSERT_EQ(two.add_item(crop(), 40), InventoryResponse::OK);

    // 40 + 150 = 190 -> necesita 4 slots, y solo hay 2
    EXPECT_EQ(two.add_item(crop(), 150), InventoryResponse::FULL_INVENTORY);

    // debe quedar intacto el inventario
    EXPECT_EQ(amount_at(two, 0), 40);
    EXPECT_TRUE(is_empty(two, 1));
}
}  // namespace WithoutIndex
namespace WithIndex {
TEST_F(InventoryTest, AddAtAnIndexOutOfRangeIsRejected) {
    EXPECT_EQ(inventory.add_item_at_index(crop(), default_size_for_inventory, 5),
              InventoryResponse::INVALID_SLOT);
}
TEST_F(InventoryTest, AddAtAnEmptyIndexPlacesTheItemThere) {
    EXPECT_EQ(inventory.add_item_at_index(crop(), 3, 7), InventoryResponse::OK);

    EXPECT_EQ(amount_at(inventory, 3), 7);
    for (uint8_t i = 0; i < default_size_for_inventory; i++) {
        if (i == 3) {
            EXPECT_FALSE(is_empty(inventory, i));
            continue;
        }  // debe estár guardado en el slot

        EXPECT_TRUE(is_empty(inventory, i));  // los demas slots siguen vacios
    }
}
TEST_F(InventoryTest, AddAtAnIndexOccupiedByAnotherItemIsRejected) {
    ASSERT_EQ(inventory.add_item_at_index(crop(strawberry), 2, 5), InventoryResponse::OK);

    EXPECT_EQ(inventory.add_item_at_index(crop(potato), 2, 5), InventoryResponse::SLOT_OCUPPIED);
    EXPECT_EQ(amount_at(inventory, 2), 5);
}
TEST_F(InventoryTest, AddAtAnIndexWithTheSameItemStacks) {
    ASSERT_EQ(inventory.add_item_at_index(crop(), 0, 20), InventoryResponse::OK);
    EXPECT_EQ(inventory.add_item_at_index(crop(), 0, 5), InventoryResponse::OK);

    EXPECT_EQ(amount_at(inventory, 0), 25);
}
TEST_F(InventoryTest, AddAtAnIndexThatWouldOverflowTheSlotIsRejectedAndUntouched) {
    ASSERT_EQ(inventory.add_item_at_index(crop(), 0, 45), InventoryResponse::OK);

    EXPECT_EQ(inventory.add_item_at_index(crop(), 0, 10), InventoryResponse::FULL_SLOT);
    EXPECT_EQ(amount_at(inventory, 0), 45);
}
TEST_F(InventoryTest, AddAToolAtAnIndexRequiresExactlyOneUnit) {
    EXPECT_EQ(inventory.add_item_at_index(tool(pickaxe), 0, 2), InventoryResponse::INVALID_AMOUNT);
    EXPECT_TRUE(is_empty(inventory, 0));

    EXPECT_EQ(inventory.add_item_at_index(tool(pickaxe), 0, 1), InventoryResponse::OK);
}
TEST_F(InventoryTest, AddARepeatedToolAtAnIndexIsRejected) {
    ASSERT_EQ(inventory.add_item(tool(pickaxe), 1), InventoryResponse::OK);

    EXPECT_EQ(inventory.add_item_at_index(tool(pickaxe), 4, 1), InventoryResponse::REPEATED_TOOL);
    EXPECT_TRUE(is_empty(inventory, 4));
}
TEST_F(InventoryTest, ReducingLessThanTheAmountKeepsTheRest) {
    ASSERT_EQ(inventory.add_item(crop(), 10), InventoryResponse::OK);

    EXPECT_EQ(inventory.reduce_amount_of_item(0, 3), InventoryResponse::OK);
    EXPECT_EQ(amount_at(inventory, 0), 7);
}
}  // namespace WithIndex

}  // namespace Add
namespace Reduce {
TEST_F(InventoryTest, ReducingToZeroFreesTheSlot) {
    ASSERT_EQ(inventory.add_item(crop(), 5), InventoryResponse::OK);

    EXPECT_EQ(inventory.reduce_amount_of_item(0, 5), InventoryResponse::OK);
    EXPECT_EQ(type_at(inventory, 0), ItemType::NONE);
    EXPECT_TRUE(is_empty(inventory, 0));
}
TEST_F(InventoryTest, AFreedSlotCanBeReused) {
    ASSERT_EQ(inventory.add_item(crop(strawberry), 5), InventoryResponse::OK);
    ASSERT_EQ(inventory.reduce_amount_of_item(0, 5), InventoryResponse::OK);

    ASSERT_EQ(inventory.add_item(crop(potato), 3), InventoryResponse::OK);
    EXPECT_EQ(amount_at(inventory, 0), 3);  // ocupa el slot 0 otra vez, no el 1
    EXPECT_TRUE(is_empty(inventory, 1));
}
TEST_F(InventoryTest, ReducingMoreThanTheAmountIsRejectedAndUntouched) {
    ASSERT_EQ(inventory.add_item(crop(), 5), InventoryResponse::OK);

    EXPECT_EQ(inventory.reduce_amount_of_item(0, 6), InventoryResponse::INSUFFICIENT_AMOUNT);
    EXPECT_EQ(amount_at(inventory, 0), 5);
}
TEST_F(InventoryTest, AToolCannotBeReduced) {
    ASSERT_EQ(inventory.add_item(tool(), 1), InventoryResponse::OK);

    EXPECT_EQ(inventory.reduce_amount_of_item(0, 1), InventoryResponse::TOOL_CANNOT_BE_DROPPED);
    EXPECT_EQ(amount_at(inventory, 0), 1);
}
TEST_F(InventoryTest, ReducingAnEmptySlotOrAnInvalidIndexIsRejected) {
    EXPECT_EQ(inventory.reduce_amount_of_item(0, ONE_UNIT), InventoryResponse::INVALID_SLOT);
    EXPECT_EQ(inventory.reduce_amount_of_item(default_size_for_inventory, ONE_UNIT),
              InventoryResponse::INVALID_SLOT);
}
}  // namespace Reduce
namespace Use {
TEST_F(InventoryTest, UsingAToolDoesNotConsumeIt) {
    auto mock = std::make_unique<MockItem>();

    // que el type del item sea TOOL
    EXPECT_CALL(*mock, get_type()).WillRepeatedly(Return(ItemType::TOOL));

    // Que se use correctamente
    EXPECT_CALL(*mock, use(_)).WillOnce(Return(ActionResultGame::OK));

    ASSERT_EQ(inventory.add_item(std::move(mock), 1), InventoryResponse::OK);

    InventoryUseContext context;
    EXPECT_EQ(inventory.use_item(0, context.context), ActionResultGame::OK);
    EXPECT_EQ(amount_at(inventory, 0), 1);  // la herramienta sigue ahi
}
TEST_F(InventoryTest, UsingANonToolConsumesOneUnit) {
    auto mock = std::make_unique<MockItem>();

    EXPECT_CALL(*mock, get_type()).WillRepeatedly(Return(ItemType::ANIMAL_PRODUCT));
    EXPECT_CALL(*mock, use(_)).WillOnce(Return(ActionResultGame::OK));


    ASSERT_EQ(inventory.add_item(std::move(mock), 3), InventoryResponse::OK);

    InventoryUseContext context;
    EXPECT_EQ(inventory.use_item(0, context.context), ActionResultGame::OK);
    EXPECT_EQ(amount_at(inventory, 0), 2);
}
TEST_F(InventoryTest, WhenUseFailsNothingIsConsumed) {
    auto mock = std::make_unique<MockItem>();

    EXPECT_CALL(*mock, get_type()).WillRepeatedly(Return(ItemType::SEED));
    EXPECT_CALL(*mock, use(_)).WillOnce(Return(ActionResultGame::NOT_READY));

    ASSERT_EQ(inventory.add_item(std::move(mock), 3), InventoryResponse::OK);

    InventoryUseContext context;
    EXPECT_EQ(inventory.use_item(0, context.context), ActionResultGame::NOT_READY);
    EXPECT_EQ(amount_at(inventory, 0), 3);
}
TEST_F(InventoryTest, UsingTheLastUnitFreesTheSlot) {
    auto mock = std::make_unique<MockItem>();

    EXPECT_CALL(*mock, get_type()).WillRepeatedly(Return(ItemType::SEED));
    EXPECT_CALL(*mock, use(_)).WillOnce(Return(ActionResultGame::OK));
    ASSERT_EQ(inventory.add_item(std::move(mock), 1), InventoryResponse::OK);

    InventoryUseContext context;
    EXPECT_EQ(inventory.use_item(0, context.context), ActionResultGame::OK);
    EXPECT_TRUE(is_empty(inventory, 0));
}
TEST_F(InventoryTest, UsingAnEmptySlotOrAnInvalidIndexReturnsFalse) {
    InventoryUseContext context;
    EXPECT_EQ(inventory.use_item(0, context.context), ActionResultGame::INVENTORY_FULL);
    EXPECT_EQ(inventory.use_item(default_size_for_inventory, context.context),
              ActionResultGame::INVENTORY_FULL);
}
}  // namespace Use
namespace List {
TEST_F(InventoryTest, ListHasOneEntryPerSlotEvenIfEmpty) {
    const auto list = inventory.list_items();

    ASSERT_EQ(list.size(), default_size_for_inventory);
    for (size_t i = 0; i < list.size(); ++i) {
        EXPECT_TRUE(is_empty(inventory, i)) << "slot " << i;
    }
}
TEST_F(InventoryTest, ListShowsTheInfoAndTheAmountOfTheOccupiedSlots) {
    ASSERT_EQ(inventory.add_item(crop(potato, queality_good), 7), InventoryResponse::OK);

    const auto list = inventory.list_items();
    EXPECT_EQ(list[0].info.item_type, static_cast<uint8_t>(ItemType::CROP));
    EXPECT_EQ(list[0].info.subtype, static_cast<uint8_t>(potato));
    EXPECT_EQ(list[0].info.quality, static_cast<uint8_t>(queality_good));
    EXPECT_EQ(list[0].amount, 7);
}
TEST_F(InventoryTest, ListKeepsTheSlotIndexesStableWhenThereAreHoles) {
    ASSERT_EQ(inventory.add_item_at_index(crop(), 0, 1), InventoryResponse::OK);
    ASSERT_EQ(inventory.add_item_at_index(crop(), 3, 2), InventoryResponse::OK);

    EXPECT_EQ(amount_at(inventory, 0), 1);
    EXPECT_TRUE(is_empty(inventory, 1));
    EXPECT_TRUE(is_empty(inventory, 2));
    EXPECT_EQ(amount_at(inventory, 3), 2);  // el indice de cada objeto es su posicion en la lista
}
}  // namespace List
}  // namespace
