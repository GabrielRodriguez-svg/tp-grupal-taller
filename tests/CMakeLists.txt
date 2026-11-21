target_sources(taller_tests
    PRIVATE
    # .cpp files
    ${CMAKE_CURRENT_SOURCE_DIR}/client/client_protocol_test.cpp
    ${CMAKE_SOURCE_DIR}/client/net/client_protocol.cpp

    common/protocol/test_quality.cpp
    common/protocol/test_crop.cpp
    common/loader/loader_test.cpp
    server/game/inventory/inventory_test.cpp
    server/game/plant/test_plant.cpp
    server/game/entity/player/vitals_tests.cpp

    ${CMAKE_SOURCE_DIR}/server/game/plant/plant.cpp
    ${CMAKE_SOURCE_DIR}/server/game/entity/player/vitals.cpp

    main.cpp
    PUBLIC
    # .h files
    server/game/inventory/item/fake_item.h
    server/game/inventory/item/mock_item.h
    )

target_include_directories(taller_tests PRIVATE ${CMAKE_SOURCE_DIR}/client)
