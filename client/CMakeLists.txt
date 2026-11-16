target_sources(taller_client
    PRIVATE
    # .cpp files
    main.cpp
    character_preview.cpp
    character_window.cpp
    client_protocol.cpp
    client.cpp
    code_overlay.cpp
    color_selector.cpp
    connect_task.cpp
    connect_window.cpp
    connection.cpp
    game_list_window.cpp
    image_button.cpp
    load_game_window.cpp
    lobby_frame.cpp
    lobby_status_message.cpp
    lobby_window.cpp
    lobby.cpp
    main_menu_window.cpp
    new_game_window.cpp
    option_selector.cpp
    receiver.cpp
    saved_games.cpp
    sender.cpp
    theme.cpp
    resources.qrc

    PUBLIC
    # .h files
    appearance.h
    character_preview.h
    character_window.h
    client_protocol.h
    client.h
    code_overlay.h
    color_selector.h
    connect_task.h
    connect_window.h
    connection.h
    game_info.h
    game_list_window.h
    image_button.h
    load_game_window.h
    lobby_frame.h
    lobby_status_message.h
    lobby_window.h
    lobby.h
    main_menu_window.h
    new_game_window.h
    option_selector.h
    receiver.h
    saved_games.h
    sender.h
    theme.h
    )

file(GLOB COMMON_SOURCES CONFIGURE_DEPENDS ${CMAKE_SOURCE_DIR}/common/*.cpp)
target_sources(taller_client PRIVATE ${COMMON_SOURCES})
