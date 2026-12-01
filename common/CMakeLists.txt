target_sources(taller_common
    PRIVATE
    # .cpp files
    printer.cpp
    input.cpp
    liberror.cpp
    resolvererror.cpp
    resolver.cpp
    socket.cpp
    protocol.cpp
    tile_codec.cpp


    PUBLIC
    # .h files
    constants.h
    printer.h
    input.h
    liberror.h
    resolvererror.h
    resolver.h
    socket.h
    thread.h
    queue.h
    protocol.h
    socket_closed_error.h
    tile_codec.h


    )

target_sources(taller_common
    PUBLIC
    center_state/game_sets.h
)

add_subdirectory(entity)
add_subdirectory(loader)
add_subdirectory(map)
add_subdirectory(protocol)
