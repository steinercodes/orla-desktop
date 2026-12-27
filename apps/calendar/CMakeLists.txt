# The calendar of Orla (spec 0032). Everything but main.cpp is in a library, for the tests. What it knows is in
# src/calendar, because the session shows it too.
file(GLOB pages RELATIVE ${CMAKE_CURRENT_SOURCE_DIR} CONFIGURE_DEPENDS qml/*.qml)
foreach(page IN LISTS pages)
    cmake_path(GET page FILENAME name)
    set_source_files_properties(${page} PROPERTIES QT_RESOURCE_ALIAS ${name})
endforeach()

qt_add_library(orla_calendar_ui STATIC)
qt_add_qml_module(orla_calendar_ui
    URI Orla.CalendarApp
    VERSION 1.0
    DEPENDENCIES QtQuick
    IMPORTS Orla Orla.App Orla.Calendar Orla.Settings
    IMPORT_PATH ${QT_QML_OUTPUT_DIRECTORY}
    QML_FILES ${pages}
)
target_link_libraries(orla_calendar_ui PUBLIC Qt6::Quick orla_calendar orla_settings)
add_dependencies(orla_calendar_ui orla_ui orla_calendarplugin orla_settingsplugin)

qt_add_executable(orla_calendar_app main.cpp)
target_link_libraries(orla_calendar_app PRIVATE
    orla_app orla_appplugin orla_calendar_ui orla_calendar_uiplugin orla_surfacesplugin)
orla_application(orla_calendar_app Calendar)
