cmake_minimum_required(VERSION 3.19)
project(StardewValleyLevelEditor LANGUAGES CXX)

find_package(Qt6 6.5 REQUIRED COMPONENTS Core Widgets)

qt_standard_project_setup()
set(CMAKE_AUTORCC ON)

qt_add_executable(StardewValleyLevelEditor
    WIN32 MACOSX_BUNDLE
    main.cpp
    mainmenu.cpp
    mainmenu.h
    mainmenu.ui
    mainwindow.cpp
    mainwindow.h
    mainwindow.ui
    assetcatalog.cpp
    assetcatalog.h
    assetdefinitions.h
    mapscene.h mapscene.cpp
    mapserializer.h mapserializer.cpp
    areaselectiontool.h areaselectiontool.cpp
    triggermanager.h triggermanager.cpp
    resources.qrc
    assetbrowserscene.h assetbrowserscene.cpp
    globals.h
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
