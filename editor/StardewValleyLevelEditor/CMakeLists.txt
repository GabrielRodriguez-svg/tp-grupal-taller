cmake_minimum_required(VERSION 3.19)
project(StardewValleyLevelEditor LANGUAGES CXX)

find_package(Qt6 6.5 REQUIRED COMPONENTS Core Widgets)

qt_standard_project_setup()
set(CMAKE_AUTORCC ON)

qt_add_executable(StardewValleyLevelEditor
    WIN32 MACOSX_BUNDLE
    main.cpp
    mainwindow.cpp
    mainwindow.h
    mainwindow.ui
    mapscene.h mapscene.cpp
    resources.qrc
    palettescene.h palettescene.cpp
    globals.h



)

target_link_libraries(StardewValleyLevelEditor
    PRIVATE
        Qt::Core
        Qt::Widgets
)

install(TARGETS StardewValleyLevelEditor
    BUNDLE  DESTINATION .
    RUNTIME DESTINATION ${CMAKE_INSTALL_BINDIR}
    LIBRARY DESTINATION ${CMAKE_INSTALL_LIBDIR}
)

qt_generate_deploy_app_script(
    TARGET StardewValleyLevelEditor
    OUTPUT_SCRIPT deploy_script
    NO_UNSUPPORTED_PLATFORM_ERROR
)
install(SCRIPT ${deploy_script})
