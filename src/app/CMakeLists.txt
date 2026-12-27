# What the applications of Orla have in common: their window, their menus and dialogs, and being open only once.
qt_add_library(orla_app STATIC)
qt_add_qml_module(orla_app
    URI Orla.App
    VERSION 1.0
    DEPENDENCIES QtQuick
    IMPORTS Orla Orla.Settings Orla.Surfaces
    IMPORT_PATH ${QT_QML_OUTPUT_DIRECTORY}
    SOURCES
        app_host.cpp app_host.h
        awake_request.cpp awake_request.h
    QML_FILES
        AppDialog.qml
        AppMenu.qml
        AppMessage.qml
        AppWindow.qml
        AskDialog.qml
        Page.qml
        TroubleStrip.qml
)
target_include_directories(orla_app PUBLIC ${CMAKE_CURRENT_SOURCE_DIR})
target_link_libraries(orla_app
    PUBLIC Qt6::Quick
    PRIVATE KF6::CoreAddons KF6::DBusAddons KF6::WindowSystem Qt6::DBus orla_icon_provider orla_settings
)
add_dependencies(orla_app orla_ui orla_settingsplugin)

# What opens with them in a session of Orla, until the person chooses something else. The name is the one that the
# specification of freedesktop gives it, so no other desktop reads it. The nested sessions have a name of their own.
install(FILES ${PROJECT_SOURCE_DIR}/resources/programs/orla-mimeapps.list DESTINATION share/applications)
configure_file(${PROJECT_SOURCE_DIR}/resources/programs/orla-mimeapps.list
    ${CMAKE_BINARY_DIR}/share/applications/orladev-mimeapps.list COPYONLY)

# Where the desktop finds the applications of the build directory: "org.orla.NAME" is its desktop entry and its icon,
# which is the one of the design with that name, or with the name that comes after it.
function(orla_application target name)
    string(TOLOWER ${name} program)
    set(icon ${program})
    if(ARGC GREATER 2)
        set(icon ${ARGV2})
    endif()
    orla_program(${target} orla-${program})
    set(ORLA_PROGRAM ${CMAKE_BINARY_DIR}/bin/orla-${program})
    configure_file(org.orla.${name}.desktop.in ${CMAKE_BINARY_DIR}/share/applications/org.orla.${name}.desktop @ONLY)
    set(ORLA_PROGRAM ${CMAKE_INSTALL_FULL_BINDIR}/orla-${program})
    configure_file(org.orla.${name}.desktop.in ${CMAKE_BINARY_DIR}/installed/org.orla.${name}.desktop @ONLY)
    install(FILES ${CMAKE_BINARY_DIR}/installed/org.orla.${name}.desktop DESTINATION share/applications)
    install(FILES ${PROJECT_SOURCE_DIR}/qml/Orla/icons/${icon}.svg DESTINATION share/icons/hicolor/scalable/apps
        RENAME org.orla.${name}.svg)
    configure_file(${PROJECT_SOURCE_DIR}/qml/Orla/icons/${icon}.svg
        ${CMAKE_BINARY_DIR}/share/icons/hicolor/scalable/apps/org.orla.${name}.svg COPYONLY)
endfunction()
