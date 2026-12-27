# The gallery of Orla (spec 0033). Everything but main.cpp is in a library, for the tests.
file(GLOB pages RELATIVE ${CMAKE_CURRENT_SOURCE_DIR} CONFIGURE_DEPENDS qml/*.qml)
foreach(page IN LISTS pages)
    cmake_path(GET page FILENAME name)
    set_source_files_properties(${page} PROPERTIES QT_RESOURCE_ALIAS ${name})
endforeach()
set_source_files_properties(qml/Albums.qml PROPERTIES QT_QML_SINGLETON_TYPE TRUE)

qt_add_library(orla_gallery_ui STATIC)
# The window that chooses files is of Orla.FilesApp. It is not in the list, because then every start would load it.
qt_add_qml_module(orla_gallery_ui
    URI Orla.GalleryApp
    VERSION 1.0
    DEPENDENCIES QtQuick
    IMPORTS Orla Orla.App Orla.Files Orla.Settings
    IMPORT_PATH ${QT_QML_OUTPUT_DIRECTORY}
    SOURCES
        favorites.cpp favorites.h
        gallery_preferences.cpp gallery_preferences.h
        picture_list.cpp picture_list.h
        pictures.cpp pictures.h
    QML_FILES ${pages}
)
target_include_directories(orla_gallery_ui PUBLIC ${CMAKE_CURRENT_SOURCE_DIR})
target_link_libraries(orla_gallery_ui
    PUBLIC KF6::CoreAddons Qt6::Quick orla_files orla_settings
    PRIVATE Qt6::Concurrent
)
add_dependencies(orla_gallery_ui orla_ui orla_files_ui orla_filesplugin orla_settingsplugin)

qt_add_executable(orla_gallery_app main.cpp)
target_link_libraries(orla_gallery_app PRIVATE
    orla_app orla_appplugin orla_files orla_files_ui orla_files_uiplugin orla_gallery_ui orla_gallery_uiplugin
    orla_surfacesplugin)
orla_application(orla_gallery_app Gallery)
