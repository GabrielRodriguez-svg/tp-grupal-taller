target_sources(taller_server_lib
    PRIVATE
    #.cpp
    games_monitor.cpp
    game.cpp
    game_actions.cpp
    game_social.cpp
    game_senders.cpp
    game_updates.cpp
    game_lifecycle.cpp
    client_message_handler.cpp
    map_catalog.cpp
    placed_decoration.cpp

    world.cpp
    world_dungeon.cpp
    world_farm.cpp
    world_queries.cpp
    community_center.cpp
    game_clock.cpp
    random_generator.cpp
    day/day_cycle.cpp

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
    placed_decoration.h

    world.h
    community_center.h
    dungeon_rules.h
    context.h
    game_clock.h
    random_generator.h
    day/day_cycle.h
    world_events.h

    code_generator.h
    configuration.h

    day/day_cycle.h

)
add_subdirectory(entity)
add_subdirectory(inventory)
add_subdirectory(map)
add_subdirectory(plant)
add_subdirectory(market)
add_subdirectory(persistence)
