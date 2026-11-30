target_sources(taller_server_lib
    PRIVATE
    acceptor.cpp
    client_handler.cpp
    receiver.cpp
    sender.cpp
    server_protocol.cpp
    server.cpp

    server_message_serializer.cpp
    message_serializer.cpp

    PUBLIC
    acceptor.h
    client_handler.h
    receiver.h
    sender.h
    server_protocol.h
    server.h

    server_message_serializer.h
    message_serializer.h
)
