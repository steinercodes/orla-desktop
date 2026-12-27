# The files of Orla (spec 0025). Everything but main.cpp is in a library, for the tests.
file(GLOB pages RELATIVE ${CMAKE_CURRENT_SOURCE_DIR} CONFIGURE_DEPENDS qml/*.qml)
# Beside the C++ types of the module, so that they see each other without an import.
foreach(page IN LISTS pages)
    cmake_path(GET page FILENAME name)
    set_source_files_properties(${page} PROPERTIES QT_RESOURCE_ALIAS ${name})
endforeach()
set_source_files_properties(qml/Herald.qml PROPERTIES QT_QML_SINGLETON_TYPE TRUE)

qt_add_library(orla_files_ui STATIC)
qt_add_qml_module(orla_files_ui
    URI Orla.FilesApp
    VERSION 1.0
    DEPENDENCIES QtQuick
    IMPORTS Orla Orla.App Orla.Files Orla.Services Orla.Settings
    IMPORT_PATH ${QT_QML_OUTPUT_DIRECTORY}
    SOURCES
        file_layout.cpp file_layout.h
    QML_FILES ${pages}
)
target_include_directories(orla_files_ui PUBLIC ${CMAKE_CURRENT_SOURCE_DIR})
target_link_libraries(orla_files_ui PUBLIC orla_files Qt6::Quick)
add_dependencies(orla_files_ui orla_ui orla_filesplugin orla_servicesplugin orla_settingsplugin)

qt_add_executable(orla_files_app main.cpp)
target_link_libraries(orla_files_app PRIVATE
    orla_app orla_appplugin orla_files orla_files_ui orla_files_uiplugin orla_surfacesplugin)
orla_application(orla_files_app Files)
