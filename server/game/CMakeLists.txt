target_sources(taller_server_lib
    PRIVATE
    #.cpp
    games_monitor.cpp
    game.cpp
    client_message_handler.cpp
    map_catalog.cpp
    placed_decoration.cpp

    world.cpp

    code_generator.cpp

    day/day_cycle.cpp


    PUBLIC
    #.h
    games_monitor.h
    game.h
    client_message_handler.h
    map_catalog.h
    game_requirements.h
    game_result.h
    action_result_game.h
    monitor_game_result.h
    ore.h
    placed_decoration.h

    world.h

    code_generator.h
    configuration.h

    day/day_cycle.h

)
add_subdirectory(entity)
add_subdirectory(inventory)
add_subdirectory(map)
add_subdirectory(plant)
add_subdirectory(market)
