# What the switcher of windows draws. KWin shows it, through the package of kwin/tabbox/orla.
qt_add_library(orla_switcher SHARED)
qt_add_qml_module(orla_switcher
    URI Orla.Switcher
    VERSION 1.0
    PLUGIN_TARGET orla_switcher
    DEPENDENCIES QtQuick
    IMPORTS Orla Orla.Settings
    IMPORT_PATH ${QT_QML_OUTPUT_DIRECTORY}
    SOURCES
        ${PROJECT_SOURCE_DIR}/src/surfaces/rounded_region.cpp ${PROJECT_SOURCE_DIR}/src/surfaces/rounded_region.h
        ${PROJECT_SOURCE_DIR}/src/surfaces/window_shape.cpp ${PROJECT_SOURCE_DIR}/src/surfaces/window_shape.h
        compositor_glass.h
        window_icon.cpp window_icon.h
    QML_FILES
        SwitcherContent.qml
        SwitcherWindow.qml
)
target_include_directories(orla_switcher PRIVATE ${CMAKE_CURRENT_SOURCE_DIR} ${PROJECT_SOURCE_DIR}/src/surfaces)
target_link_libraries(orla_switcher PRIVATE KF6::WindowSystem Qt6::Quick)
add_dependencies(orla_switcher orla_ui orla_settingsplugin)
orla_shared_module(orla_switcher orla_switcher Orla/Switcher)
