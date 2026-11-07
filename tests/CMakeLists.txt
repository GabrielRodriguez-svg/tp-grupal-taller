target_sources(taller_tests
    PRIVATE
    # .cpp files
    test_plant.cpp
    test_quality.cpp
    ${CMAKE_SOURCE_DIR}/server/game/plant.cpp
    PUBLIC
    # .h files
    )