target_sources(taller_client
    PRIVATE
    # .cpp files
    main.cpp
    client_protocol.cpp
    client.cpp
    connect_task.cpp
    connect_window.cpp
    connection.cpp
    image_button.cpp
    join_game_window.cpp
    lobby_frame.cpp
    lobby_window.cpp
    lobby.cpp
    main_menu_window.cpp
    receiver.cpp
    sender.cpp
    theme.cpp
    resources.qrc

    PUBLIC
    # .h files
    client_protocol.h
    client.h
    connect_task.h
    connect_window.h
    connection.h
    image_button.h
    join_game_window.h
    lobby_frame.h
    lobby_window.h
    lobby.h
    main_menu_window.h
    receiver.h
    sender.h
    theme.h
    )
