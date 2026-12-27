# The calculator of Orla (spec 0030). Everything but main.cpp is in a library, for the tests.
pkg_check_modules(MPFR REQUIRED IMPORTED_TARGET mpfr>=4.2)

file(GLOB pages RELATIVE ${CMAKE_CURRENT_SOURCE_DIR} CONFIGURE_DEPENDS qml/*.qml)
foreach(page IN LISTS pages)
    cmake_path(GET page FILENAME name)
    set_source_files_properties(${page} PROPERTIES QT_RESOURCE_ALIAS ${name})
endforeach()

qt_add_library(orla_calculator_ui STATIC)
qt_add_qml_module(orla_calculator_ui
    URI Orla.CalculatorApp
    VERSION 1.0
    DEPENDENCIES QtQuick
    IMPORTS Orla Orla.App
    IMPORT_PATH ${QT_QML_OUTPUT_DIRECTORY}
    SOURCES
        calculator.cpp calculator.h
        calculator_preferences.cpp calculator_preferences.h
        expression.cpp expression.h
        real.cpp real.h
    QML_FILES ${pages}
)
target_include_directories(orla_calculator_ui PUBLIC ${CMAKE_CURRENT_SOURCE_DIR})
target_link_libraries(orla_calculator_ui PUBLIC PkgConfig::MPFR Qt6::Quick orla_settings)
add_dependencies(orla_calculator_ui orla_ui orla_settingsplugin)

qt_add_executable(orla_calculator_app main.cpp)
target_link_libraries(orla_calculator_app PRIVATE
    orla_app orla_appplugin orla_calculator_ui orla_calculator_uiplugin orla_surfacesplugin)
orla_application(orla_calculator_app Calculator calc)
