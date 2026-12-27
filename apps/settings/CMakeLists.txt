# The settings of Orla (spec 0014). Everything but main.cpp is in a library, for the tests.
file(GLOB pages RELATIVE ${CMAKE_CURRENT_SOURCE_DIR} CONFIGURE_DEPENDS qml/*.qml)
# Beside the C++ types of the module, so that they see each other without an import.
foreach(page IN LISTS pages)
    cmake_path(GET page FILENAME name)
    set_source_files_properties(${page} PROPERTIES QT_RESOURCE_ALIAS ${name})
endforeach()
set_source_files_properties(qml/Guide.qml qml/Moment.qml PROPERTIES QT_QML_SINGLETON_TYPE TRUE)

qt_add_library(orla_settings_ui STATIC)
qt_add_qml_module(orla_settings_ui
    URI Orla.SettingsApp
    VERSION 1.0
    DEPENDENCIES QtQuick
    IMPORTS Orla Orla.App Orla.Services Orla.Settings
    IMPORT_PATH ${QT_QML_OUTPUT_DIRECTORY}
    SOURCES
        desktop_list.cpp desktop_list.h
        preference_copy.cpp preference_copy.h
        program_list.cpp program_list.h
        shortcut_list.cpp shortcut_list.h
        system_facts.cpp system_facts.h
    QML_FILES ${pages}
)
target_include_directories(orla_settings_ui PUBLIC ${CMAKE_CURRENT_SOURCE_DIR})
target_compile_definitions(orla_settings_ui PRIVATE
    ORLA_VERSION="${PROJECT_VERSION}" ORLA_HOMEPAGE="${PROJECT_HOMEPAGE_URL}")
target_link_libraries(orla_settings_ui
    PUBLIC orla_files orla_files_ui orla_launcher orla_services orla_settings orla_shortcuts Qt6::DBus Qt6::Quick
    PRIVATE KF6::CoreAddons KF6::GuiAddons KF6::WindowSystem orla_icon_provider
)
add_dependencies(orla_settings_ui orla_ui orla_filesplugin orla_files_uiplugin orla_servicesplugin orla_settingsplugin)

qt_add_executable(orla_settings_app main.cpp)
target_link_libraries(orla_settings_app PRIVATE
    orla_app orla_appplugin orla_files_uiplugin orla_settings_ui orla_settings_uiplugin orla_surfacesplugin)
orla_application(orla_settings_app Settings)
