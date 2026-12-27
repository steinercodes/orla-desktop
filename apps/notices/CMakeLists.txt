# The notices of Orla (spec 0028). Everything but main.cpp is in a library, for the tests.
file(GLOB pages RELATIVE ${CMAKE_CURRENT_SOURCE_DIR} CONFIGURE_DEPENDS qml/*.qml)
foreach(page IN LISTS pages)
    cmake_path(GET page FILENAME name)
    set_source_files_properties(${page} PROPERTIES QT_RESOURCE_ALIAS ${name})
endforeach()

qt_add_library(orla_notices_ui STATIC)
qt_add_qml_module(orla_notices_ui
    URI Orla.NoticesApp
    VERSION 1.0
    DEPENDENCIES QtQuick
    IMPORTS Orla Orla.App Orla.Notices Orla.Services
    IMPORT_PATH ${QT_QML_OUTPUT_DIRECTORY}
    QML_FILES ${pages}
)
target_link_libraries(orla_notices_ui PUBLIC Qt6::Quick)
add_dependencies(orla_notices_ui orla_ui orla_noticesplugin orla_servicesplugin orla_settingsplugin)

qt_add_executable(orla_notices_app main.cpp)
target_link_libraries(orla_notices_app PRIVATE
    orla_app orla_appplugin orla_notices orla_notices_ui orla_notices_uiplugin orla_surfacesplugin)
orla_application(orla_notices_app Notices)
