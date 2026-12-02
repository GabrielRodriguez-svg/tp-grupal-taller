cmake_minimum_required(VERSION 3.21)
project(StardewValleyLevelEditor LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 20)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

# Ubuntu 24.04 ships Qt 6.4.2?
find_package(Qt6 6.4 REQUIRED COMPONENTS Core Widgets)

qt_standard_project_setup()
set(CMAKE_AUTORCC ON)

# Sources grouped by module (one folder per module)
set(EDITOR_CORE_SOURCES
    core/editor_config.h
    core/editor_paths.h core/editor_paths.cpp
    core/grid.h
    core/tile_ref.h core/tile_ref.cpp
    core/zone_type.h
)

set(EDITOR_CATALOG_SOURCES
    catalog/asset_library.h catalog/asset_library.cpp
    catalog/asset_definitions.h
)

set(EDITOR_MODEL_SOURCES
    model/prefab_placement.h
    model/map_location.h
    model/trigger.h
    model/sub_zone.h model/sub_zone.cpp
    model/zone.h model/zone.cpp
    model/map_document.h model/map_document.cpp
    model/map_validator.h model/map_validator.cpp
)

set(EDITOR_IO_SOURCES
    io/map_serializer.h io/map_serializer.cpp
    io/sub_zone_json.h io/sub_zone_json.cpp
    io/tileset_manifest.h io/tileset_manifest.cpp
)

set(EDITOR_SCENE_SOURCES
    scene/map_scene.h scene/map_scene.cpp
    scene/asset_browser_scene.h scene/asset_browser_scene.cpp
)

set(EDITOR_TOOLS_SOURCES
    tools/brush.h tools/brush.cpp
    tools/brush_state.h tools/brush_state.cpp
    tools/map_tool.h
    tools/paint_tool.h tools/paint_tool.cpp
    tools/trigger_tool.h tools/trigger_tool.cpp
    tools/trigger_manager.h tools/trigger_manager.cpp
)

set(EDITOR_UI_SOURCES
    ui/main_menu.h ui/main_menu.cpp ui/main_menu.ui
    ui/main_window.h ui/main_window.cpp ui/main_window.ui
    ui/map_view.h ui/map_view.cpp
    ui/asset_browser_panel.h ui/asset_browser_panel.cpp
    ui/sub_zone_drawer.h ui/sub_zone_drawer.cpp
    ui/sub_zone_size_dialog.h ui/sub_zone_size_dialog.cpp ui/sub_zone_size_dialog.ui
    ui/message_dialog.h ui/message_dialog.cpp ui/message_dialog.ui
    ui/overlay_dialog.h
)

qt_add_executable(StardewValleyLevelEditor
    WIN32 MACOSX_BUNDLE
    main.cpp
    ${EDITOR_CORE_SOURCES}
    ${EDITOR_CATALOG_SOURCES}
    ${EDITOR_MODEL_SOURCES}
    ${EDITOR_IO_SOURCES}
    ${EDITOR_SCENE_SOURCES}
    ${EDITOR_TOOLS_SOURCES}
    ${EDITOR_UI_SOURCES}
    resources/resources.qrc
)

# Includes are written relative to this folder (e.g. "scene/map_scene.h")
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

if(PROJECT_IS_TOP_LEVEL)
    include(GNUInstallDirs)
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
endif()
