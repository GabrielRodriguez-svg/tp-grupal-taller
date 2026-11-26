file(GLOB_RECURSE CLIENT_SOURCES CONFIGURE_DEPENDS ${CMAKE_CURRENT_SOURCE_DIR}/*.cpp)
file(GLOB_RECURSE CLIENT_HEADERS CONFIGURE_DEPENDS ${CMAKE_CURRENT_SOURCE_DIR}/*.h)

target_sources(taller_client PRIVATE
    ${CLIENT_SOURCES}
    ${CLIENT_HEADERS}
    assets/resources.qrc

    # common/: temporal, hasta que taller_common incluya estos .cpp
    ${CMAKE_SOURCE_DIR}/common/socket.cpp
    ${CMAKE_SOURCE_DIR}/common/resolver.cpp
    ${CMAKE_SOURCE_DIR}/common/protocol.cpp
)

target_link_libraries(taller_client taller_common)

target_include_directories(taller_client PRIVATE ${CMAKE_SOURCE_DIR} ${CMAKE_SOURCE_DIR}/client)

target_compile_definitions(taller_client PRIVATE
    ASSETS_DIR="${CMAKE_CURRENT_SOURCE_DIR}/assets"
    REPO_ROOT="${CMAKE_SOURCE_DIR}")
