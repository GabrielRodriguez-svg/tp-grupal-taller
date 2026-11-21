target_sources(taller_server_lib
    PRIVATE
    #.cpp

    PUBLIC
    #.h
    commands/command_factory.h
    commands/command.h
)

add_subdirectory(game)
add_subdirectory(net)
