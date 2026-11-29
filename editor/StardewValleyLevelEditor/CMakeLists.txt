cmake_minimum_required(VERSION 3.19)
project(StardewValleyLevelEditor LANGUAGES CXX)

find_package(Qt6 6.5 REQUIRED COMPONENTS Core Widgets)

qt_standard_project_setup()
set(CMAKE_AUTORCC ON)

# Sources grouped by module (one folder per module)
set(EDITOR_CORE_SOURCES
    core/globals.h
)

set(EDITOR_CATALOG_SOURCES
    catalog/assetcatalog.h catalog/assetcatalog.cpp
    catalog/assetdefinitions.h
)

set(EDITOR_IO_SOURCES
    io/mapserializer.h io/mapserializer.cpp
)

set(EDITOR_SCENE_SOURCES
    scene/mapscene.h scene/mapscene.cpp
    scene/assetbrowserscene.h scene/assetbrowserscene.cpp
)

set(EDITOR_TOOLS_SOURCES
    tools/areaselectiontool.h tools/areaselectiontool.cpp
    tools/triggermanager.h tools/triggermanager.cpp
)

set(EDITOR_UI_SOURCES
    ui/mainmenu.h ui/mainmenu.cpp ui/mainmenu.ui
    ui/mainwindow.h ui/mainwindow.cpp ui/mainwindow.ui
)

qt_add_executable(StardewValleyLevelEditor
    WIN32 MACOSX_BUNDLE
    main.cpp
    ${EDITOR_CORE_SOURCES}
    ${EDITOR_CATALOG_SOURCES}
    ${EDITOR_IO_SOURCES}
    ${EDITOR_SCENE_SOURCES}
    ${EDITOR_TOOLS_SOURCES}
    ${EDITOR_UI_SOURCES}
    resources/resources.qrc
)

# Includes are written relative to this folder (e.g. "scene/mapscene.h")
target_include_directories(StardewValleyLevelEditor
    PRIVATE
        ${CMAKE_CURRENT_SOURCE_DIR}
)

target_compile_definitions(StardewValleyLevelEditor
    PRIVATE
        PROJECT_ROOT_DIR="${CMAKE_CURRENT_SOURCE_DIR}/../.."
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
