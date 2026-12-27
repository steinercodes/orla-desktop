# What the person sees when the shell does not open (spec 0035). It needs as little as possible: the look of Orla and its
# preferences, but none of the services.
qt_add_executable(orla_recovery main.cpp)
qt_add_qml_module(orla_recovery
    URI Orla.Recovery
    VERSION 1.0
    DEPENDENCIES QtQuick
    IMPORTS Orla Orla.Settings
    IMPORT_PATH ${QT_QML_OUTPUT_DIRECTORY}
    SOURCES terminal.cpp terminal.h
    QML_FILES qml/Main.qml
)
target_link_libraries(orla_recovery PRIVATE orla_settings Qt6::Quick)
add_dependencies(orla_recovery orla_ui orla_settingsplugin)
orla_helper(orla_recovery orla-recovery)
