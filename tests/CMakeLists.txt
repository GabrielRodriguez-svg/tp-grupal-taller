target_sources(taller_tests
    PRIVATE
    # .cpp files
    ${CMAKE_CURRENT_SOURCE_DIR}/client/client_protocol_test.cpp
    ${CMAKE_SOURCE_DIR}/client/net/client_protocol.cpp
    ${CMAKE_SOURCE_DIR}/common/socket.cpp
    ${CMAKE_SOURCE_DIR}/common/resolver.cpp
    ${CMAKE_SOURCE_DIR}/common/protocol.cpp
    PUBLIC
    # .h files
    )

target_include_directories(taller_tests PRIVATE ${CMAKE_SOURCE_DIR}/client)
