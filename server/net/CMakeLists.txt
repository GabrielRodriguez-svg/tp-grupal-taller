target_sources(taller_server_lib
    PRIVATE
    acceptor.h
    client_handler.h
    receiver.h
    sender.h
    server_protocol.h
    server.h

    PUBLIC
    acceptor.cpp
    client_handler.cpp
    receiver.cpp
    sender.cpp
    server_protocol.cpp
    server.cpp
)
