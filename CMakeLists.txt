cmake_minimum_required(VERSION 3.24)

if (POLICY CMP0135)
    cmake_policy(SET CMP0135 NEW)
endif()

if (NOT DEFINED CMAKE_CXX_STANDARD)
    set(CMAKE_CXX_STANDARD 20)
endif()

set(CMAKE_CXX_EXTENSIONS ON)
set(CMAKE_EXPORT_COMPILE_COMMANDS ON)

project(taller_tp
    VERSION 1.0
    HOMEPAGE_URL "https://github.com/URL-HERE"
    LANGUAGES CXX
    )

set(TALLER_APP_NAME "taller" CACHE STRING "Nombre del TP (carpetas de instalación)")
option(TALLER_INSTALLED "Compilar con las rutas de ~/.local en lugar de las del repo" OFF)

if(TALLER_INSTALLED)
    set(TALLER_DATA_DIR "$ENV{HOME}/.local/share/${TALLER_APP_NAME}")
    set(TALLER_CONFIG_DIR "$ENV{HOME}/.config/${TALLER_APP_NAME}")
else()
    set(TALLER_DATA_DIR "${CMAKE_SOURCE_DIR}")
    set(TALLER_CONFIG_DIR "${CMAKE_SOURCE_DIR}")
endif()

add_compile_definitions(
    TALLER_DATA_DIR="${TALLER_DATA_DIR}"
    TALLER_CONFIG_DIR="${TALLER_CONFIG_DIR}")

# Los binarios instalados buscan sus bibliotecas propias en ~/.local/lib/NAME
set(CMAKE_INSTALL_RPATH "$ORIGIN/../lib/${TALLER_APP_NAME}")

option(TALLER_TESTS "Enable / disable tests." ON)
option(TALLER_CLIENT "Enable / disable client program." OFF)
option(TALLER_SERVER "Enable / disable server program." ON)
option(TALLER_EDITOR "Enable / disable editor program." OFF)
option(TALLER_MAKE_WARNINGS_AS_ERRORS "Enable / disable warnings as errors." OFF)

message(CMAKE_CXX_COMPILER_ID="${CMAKE_CXX_COMPILER_ID}")

# Define target: lib common between client, server and editor programs
# HEY TODO XXX: change the name to something that you like
add_library(taller_common STATIC)
add_library(taller_server_lib STATIC)


#includes external dependencies

include(FetchContent)
FetchContent_Declare(nlohmann_json
    URL https://github.com/nlohmann/json/releases/download/v3.11.3/json.tar.xz)

include(FetchContent)
FetchContent_Declare(
    tomlplusplus
    GIT_REPOSITORY https://github.com/marzer/tomlplusplus.git
    GIT_TAG        v3.4.0
)
FetchContent_MakeAvailable(nlohmann_json tomlplusplus)
# Example add library: target_link_libraries(MyApp tomlplusplus::tomlplusplus)


# add the source files that make the lib
# HEY!! TODO XXX: add more subfolders here
add_subdirectory(common/)
add_subdirectory(server/)


# set compiler warnings to the targets
include(cmake/CompilerWarnings.cmake)
set_project_warnings(taller_common ${TALLER_MAKE_WARNINGS_AS_ERRORS} FALSE)
set_project_warnings(taller_server_lib ${TALLER_MAKE_WARNINGS_AS_ERRORS} FALSE)

# Say where the headers will be found required by library target
# Make this PUBLIC so any dependant linking lib will inherit this
# location (so our dependants will not have to explicitly request this)
target_include_directories(taller_common PUBLIC .)
target_include_directories(taller_server_lib PUBLIC .)

target_link_libraries(taller_common PUBLIC nlohmann_json::nlohmann_json tomlplusplus::tomlplusplus)
target_link_libraries(taller_server_lib PUBLIC taller_common)


# HEY!! TODO XXX: you need to install some runtime and dev libraries *before*
# compiling the client/editor code.
#
# In xubuntu 24.04 these are:
#
# sudo apt-get install libopus-dev libopusfile-dev libxmp-dev libfluidsynth-dev fluidsynth libwavpack1 libwavpack-dev libfreetype-dev wavpack
#

# Install libSDL2 and libSDL2pp (for client or editor)
# HEY!! TODO XXX: add more dependendies (either for client, server or editor)
if(TALLER_CLIENT OR TALLER_EDITOR)
    include(FetchContent)
    FetchContent_Declare(
        SDL2
        GIT_REPOSITORY https://github.com/libsdl-org/SDL.git
        GIT_TAG release-2.30.8
        GIT_SHALLOW TRUE
        GIT_PROGRESS TRUE
        OVERRIDE_FIND_PACKAGE
    )

    FetchContent_Declare(
        SDL2_image
        GIT_REPOSITORY https://github.com/libsdl-org/SDL_image.git
        GIT_TAG release-2.8.2
        GIT_SHALLOW TRUE
        GIT_PROGRESS TRUE
        OVERRIDE_FIND_PACKAGE
    )

    FetchContent_Declare(
        SDL2_mixer
        GIT_REPOSITORY https://github.com/libsdl-org/SDL_mixer.git
        GIT_TAG release-2.8.0
        GIT_SHALLOW TRUE
        GIT_PROGRESS TRUE
        OVERRIDE_FIND_PACKAGE
    )

    FetchContent_Declare(
        SDL2_ttf
        GIT_REPOSITORY https://github.com/libsdl-org/SDL_ttf.git
        GIT_TAG release-2.22.0
        GIT_SHALLOW TRUE
        GIT_PROGRESS TRUE
        OVERRIDE_FIND_PACKAGE
    )

    FetchContent_Declare(
        libSDL2pp
        OVERRIDE_FIND_PACKAGE
        URL https://github.com/libSDL2pp/libSDL2pp/archive/cc198c9a5657048bee67ece82de620b2d5661084.zip
    )

    set(SDL2PP_WITH_MIXER ON)
    set(SDL2PP_WITH_TTF ON)
    set(SDL2PP_WITH_IMAGE ON)
    FetchContent_MakeAvailable(SDL2 SDL2_image SDL2_mixer SDL2_ttf libSDL2pp)
    # Las bibliotecas instaladas se buscan entre sí en su propia carpeta
    set_target_properties(SDL2pp SDL2_image SDL2_ttf SDL2_mixer
        PROPERTIES INSTALL_RPATH "$ORIGIN")
endif()

# Program section
# ---------------
if(TALLER_CLIENT)
    # HEY!! TODO XXX: Change the name of the executable to the one you like!
    add_executable(taller_client)

    # Make them depend on taller_common lib
    add_dependencies(taller_client taller_common SDL2pp::SDL2pp)

    find_package(QT NAMES Qt6 Qt5 REQUIRED COMPONENTS Widgets)
    find_package(Qt${QT_VERSION_MAJOR} REQUIRED COMPONENTS Widgets)

    # Add source files and enable warnings
    # HEY!! TODO XXX: add more subfolders here
    add_subdirectory(client)

    set_project_warnings(taller_client ${TALLER_MAKE_WARNINGS_AS_ERRORS} FALSE)

    # add libSDL2pp's headers
    target_include_directories(taller_client PRIVATE ${libSDL2pp_SOURCE_DIR})

    # Link the taller_common lib target
    set_target_properties(taller_client PROPERTIES AUTOMOC ON AUTOUIC ON AUTORCC ON)
    target_link_libraries(taller_client taller_common SDL2pp::SDL2pp Qt${QT_VERSION_MAJOR}::Widgets)
endif()

if(TALLER_SERVER)
    # HEY!! TODO XXX: Change the name of the executable to the one you like!
    add_executable(taller_server server/main.cpp)

    # Make them depend on taller_common lib
    add_dependencies(taller_server taller_common)

    # Add source files and enable warnings
    # HEY!! TODO XXX: add more subfolders here
    # add_subdirectory(server)

    set_project_warnings(taller_server ${TALLER_MAKE_WARNINGS_AS_ERRORS} FALSE)

    # Link the taller_common lib target
    target_link_libraries(taller_server taller_server_lib taller_common)
endif()

if(TALLER_EDITOR)
    # HEY!! TODO XXX: Change the name of the executable to the one you like!
    add_executable(taller_editor)

    # Make them depend on taller_common lib
    add_dependencies(taller_editor taller_common SDL2pp::SDL2pp)

    # Add source files and enable warnings
    # HEY!! TODO XXX: add more subfolders here
    add_subdirectory(editor)

    set_project_warnings(taller_editor ${TALLER_MAKE_WARNINGS_AS_ERRORS} FALSE)

    # add libSDL2pp's headers
    target_include_directories(taller_editor PRIVATE ${libSDL2pp_SOURCE_DIR})

    # Link the taller_common lib target
    target_link_libraries(taller_editor taller_common SDL2pp::SDL2pp)
endif()

# Instalación (la usa install.sh: binarios a bin/, recursos a share/NAME/)
# ---------------------------------------------------------------------
if(TALLER_SERVER)
    install(TARGETS taller_server RUNTIME DESTINATION bin COMPONENT taller)
endif()
if(TALLER_CLIENT)
    install(TARGETS taller_client RUNTIME DESTINATION bin COMPONENT taller)
    install(TARGETS SDL2pp SDL2_image SDL2_ttf SDL2_mixer
            LIBRARY DESTINATION lib/${TALLER_APP_NAME}
            NAMELINK_SKIP COMPONENT taller)
endif()

install(DIRECTORY assets maps DESTINATION share/${TALLER_APP_NAME} COMPONENT taller
        PATTERN "*.psd" EXCLUDE
        PATTERN ".DS_Store" EXCLUDE)
install(DIRECTORY client/assets DESTINATION share/${TALLER_APP_NAME}/client COMPONENT taller
        PATTERN "*.psd" EXCLUDE
        PATTERN ".DS_Store" EXCLUDE)
install(FILES common/tilesets.json DESTINATION share/${TALLER_APP_NAME}/common COMPONENT taller)
install(FILES config.toml DESTINATION ${TALLER_CONFIG_DIR} COMPONENT taller)

# Testing section
# ---------------

if(TALLER_TESTS)
    enable_testing()

    # Let's use google test
    include(FetchContent)
    FetchContent_Declare(
        googletest
        URL https://github.com/google/googletest/archive/03597a01ee50ed33e9dfd640b249b4be3799d395.zip
    )

    # For Windows: Prevent overriding the parent project's compiler/linker settings
    # (borrowed from https://google.github.io/googletest/quickstart-cmake.html)
    set(gtest_force_shared_crt ON CACHE BOOL "" FORCE)
    FetchContent_MakeAvailable(googletest)
    include(GoogleTest)

    # target for testing
    # HEY!! TODO XXX: Change the name of the executable to the one you like!
    add_executable(taller_tests)

    # HEY!! TODO XXX: I'm assuming that the code under testing is in taller_common
    # Change this if you have to.
    add_dependencies(taller_tests taller_common taller_server_lib)

    # Say where to find the xoz headers
    # HEY!! TODO XXX: add more subfolders here
    target_include_directories(taller_tests PUBLIC .)
    target_include_directories(taller_tests PUBLIC ${CMAKE_SOURCE_DIR}/client)

    # Add the source files to the taller_tests target
    # HEY!! TODO XXX: add more subfolders here
    add_subdirectory(tests/)

    # Set the compiler warnings to the tests target (but be a little lesser strict)
    set_project_warnings(taller_tests ${TALLER_MAKE_WARNINGS_AS_ERRORS} TRUE)

    # Say where googletest headers can be found
    target_include_directories(taller_tests
        PUBLIC
        ${gtest_SOURCE_DIR}/include
        ${gmock_SOURCE_DIR}/include
        )

    # HEY!! TODO XXX: I'm assuming that the code under testing is in taller_common
    # Change this if you have to.
    target_link_libraries(taller_tests
        taller_server_lib
        taller_common
        GTest::gtest_main
        GTest::gmock
    )

    gtest_discover_tests(taller_tests)
endif()
