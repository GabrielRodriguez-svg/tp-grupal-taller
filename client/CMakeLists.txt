target_sources(taller_client
    PRIVATE
    # .cpp files
    main.cpp
    client_protocol.cpp
    client.cpp
    connect_window.cpp
    connection.cpp
    receiver.cpp
    sender.cpp

    PUBLIC
    # .h files
    client_protocol.h
    client.h
    connect_window.h
    connection.h
    receiver.h
    sender.h
    )
