# The notes of Orla (spec 0029). Everything but main.cpp is in a library, for the tests.
file(GLOB pages RELATIVE ${CMAKE_CURRENT_SOURCE_DIR} CONFIGURE_DEPENDS qml/*.qml)
foreach(page IN LISTS pages)
    cmake_path(GET page FILENAME name)
    set_source_files_properties(${page} PROPERTIES QT_RESOURCE_ALIAS ${name})
endforeach()
set_source_files_properties(qml/OpenNotes.qml PROPERTIES QT_QML_SINGLETON_TYPE TRUE)

qt_add_library(orla_notes_ui STATIC)
qt_add_qml_module(orla_notes_ui
    URI Orla.NotesApp
    VERSION 1.0
    DEPENDENCIES QtQuick
    IMPORTS Orla Orla.App Orla.Files
    IMPORT_PATH ${QT_QML_OUTPUT_DIRECTORY}
    SOURCES
        note_document.cpp note_document.h
        note_drafts.cpp note_drafts.h
        note_list.cpp note_list.h
        note_preferences.cpp note_preferences.h
        note_rescue.cpp note_rescue.h
        text_file.cpp text_file.h
        text_search.cpp text_search.h
    QML_FILES ${pages}
)
target_include_directories(orla_notes_ui PUBLIC ${CMAKE_CURRENT_SOURCE_DIR})
target_link_libraries(orla_notes_ui
    PUBLIC KF6::CoreAddons Qt6::Quick orla_files orla_settings
    PRIVATE Qt6::Concurrent
)
add_dependencies(orla_notes_ui orla_ui orla_filesplugin orla_settingsplugin)

qt_add_executable(orla_notes_app main.cpp)
target_link_libraries(orla_notes_app PRIVATE
    orla_app orla_appplugin orla_notes_ui orla_notes_uiplugin orla_surfacesplugin)
orla_application(orla_notes_app Notes)
