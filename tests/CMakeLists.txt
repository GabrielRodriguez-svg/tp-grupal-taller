target_sources(taller_tests
    PRIVATE
    # .cpp files

    common/protocol/test_quality.cpp
    common/protocol/test_crop.cpp
    common/loader/loader_test.cpp
    server/game/inventory/inventory_test.cpp
    server/game/plant/test_plant.cpp
    server/game/entity/player/vitals_tests.cpp
    server/game/day/day_cycle_test.cpp
    server/game/map/runtime/runtime_zone_tests.cpp
    server/game/entity/collision_checker_test.cpp
    server/game/entity/enemy_behavior_test.cpp
    server/game/dungeon_rules_test.cpp
    server/game/community_center_test.cpp
    server/game/simple_classes_test.cpp
    common/loader/toml_loader_test.cpp

    ${CMAKE_SOURCE_DIR}/server/game/plant/plant.cpp
    ${CMAKE_SOURCE_DIR}/server/game/entity/player/vitals.cpp
    ${CMAKE_SOURCE_DIR}/server/game/day/day_cycle.cpp

    main.cpp
    PUBLIC
    # .h files
    server/game/inventory/item/fake_item.h
    server/game/inventory/item/mock_item.h
    )
