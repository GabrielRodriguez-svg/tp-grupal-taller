target_sources(taller_server_lib
    PRIVATE
    #.cpp
    appearance.cpp
    games_monitor.cpp
    game.cpp

    map_catalog.cpp

    player.cpp


    PUBLIC
    #.h
    appearance.h
    games_monitor.h
    game.h

    map_catalog.h

    player.h

)
add_subdirectory(inventory)
add_subdirectory(map)
