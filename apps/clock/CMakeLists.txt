# The clock of Orla (spec 0031). Everything but main.cpp is in a library, for the tests.
pkg_check_modules(ICU REQUIRED IMPORTED_TARGET icu-i18n>=74 icu-uc)

file(GLOB pages RELATIVE ${CMAKE_CURRENT_SOURCE_DIR} CONFIGURE_DEPENDS qml/*.qml)
foreach(page IN LISTS pages)
    cmake_path(GET page FILENAME name)
    set_source_files_properties(${page} PROPERTIES QT_RESOURCE_ALIAS ${name})
endforeach()

qt_add_library(orla_clock_ui STATIC)
qt_add_qml_module(orla_clock_ui
    URI Orla.ClockApp
    VERSION 1.0
    DEPENDENCIES QtQuick
    IMPORTS Orla Orla.App Orla.Services Orla.Settings
    IMPORT_PATH ${QT_QML_OUTPUT_DIRECTORY}
    SOURCES
        city_names.cpp city_names.h
        world_clock.cpp world_clock.h
    QML_FILES ${pages}
)
target_include_directories(orla_clock_ui PUBLIC ${CMAKE_CURRENT_SOURCE_DIR})
target_link_libraries(orla_clock_ui PUBLIC Qt6::Quick orla_services orla_settings PRIVATE PkgConfig::ICU orla_launcher)
add_dependencies(orla_clock_ui orla_ui orla_servicesplugin orla_settingsplugin)

qt_add_executable(orla_clock_app main.cpp)
target_link_libraries(orla_clock_app PRIVATE
    orla_app orla_appplugin orla_clock_ui orla_clock_uiplugin orla_surfacesplugin)
orla_application(orla_clock_app Clock)
