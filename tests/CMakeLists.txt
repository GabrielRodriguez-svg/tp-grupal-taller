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
    client/net/test_client_protocol.cpp
    client/net/test_round_trip.cpp
    server/game/market/price_calculator_test.cpp
    server/game/market/merchant_rules_test.cpp
    server/game/market/market_command_test.cpp
    server/game/market/product_names_test.cpp
    server/game/market/market_prices_test.cpp
    server/game/market/market_test.cpp
    server/game/market/market_chat_test.cpp
    server/game/market/merchant_names_test.cpp
    server/game/market/market_catalog_test.cpp
    server/game/inventory/item/item_factory_test.cpp
    server/game/community_center_progress_test.cpp
    server/game/persistence/saved_game_test.cpp
    server/game/persistence/save_store_test.cpp
    server/game/game_clock_test.cpp
    server/game/game_cheats_test.cpp

    ${CMAKE_SOURCE_DIR}/server/game/plant/plant.cpp
    ${CMAKE_SOURCE_DIR}/server/game/entity/player/vitals.cpp
    ${CMAKE_SOURCE_DIR}/server/game/day/day_cycle.cpp
    ${CMAKE_SOURCE_DIR}/client/net/client_protocol.cpp
    ${CMAKE_SOURCE_DIR}/server/game/market/price_calculator.cpp
    ${CMAKE_SOURCE_DIR}/server/game/market/merchant_rules.cpp
    ${CMAKE_SOURCE_DIR}/server/game/market/market_command.cpp
    ${CMAKE_SOURCE_DIR}/server/game/market/product_names.cpp
    ${CMAKE_SOURCE_DIR}/server/game/market/market_prices.cpp
    ${CMAKE_SOURCE_DIR}/server/game/market/market.cpp
    ${CMAKE_SOURCE_DIR}/server/game/market/market_chat.cpp
    ${CMAKE_SOURCE_DIR}/server/game/market/merchant_names.cpp

    main.cpp
    PUBLIC
    # .h files
    server/game/inventory/item/fake_item.h
    server/game/inventory/item/mock_item.h
    )
