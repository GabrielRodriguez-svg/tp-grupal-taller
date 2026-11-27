target_sources(taller_server_lib
    PRIVATE
    # .cpp files
    entity.cpp
    player/appearance.cpp
    player/player.cpp
    player/vitals.cpp
    player/wallet.cpp

    position.cpp

    entity_id_generator.cpp


    PUBLIC
    # .h files
    entity.h
    player/appearance.h
    player/player.h
    player/vitals.h
    player/wallet.h

    position.h

    entity_id_generator.h

    )
