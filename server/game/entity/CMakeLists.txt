target_sources(taller_server_lib
    PRIVATE
    # .cpp files
    player/appearance.cpp
    player/player.cpp
    player/position.cpp
    player/vitals.cpp
    player/wallet.cpp


    PUBLIC
    # .h files
    player/appearance.h
    player/player.h
    player/position.h
    player/vitals.h
    player/wallet.h

    )
