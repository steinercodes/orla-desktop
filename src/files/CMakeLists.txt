# Files and folders: what is in them, what a person does with them, and how they are called and shown (spec 0025). For the
# applications and for the shell. The work on the disc is the one of KIO; its dialogs are not used (ADR 0018).
file(GLOB parts RELATIVE ${CMAKE_CURRENT_SOURCE_DIR} CONFIGURE_DEPENDS qml/*.qml)
# Beside the C++ types of the module, so that they see each other without an import.
foreach(part IN LISTS parts)
    cmake_path(GET part FILENAME name)
    set_source_files_properties(${part} PROPERTIES QT_RESOURCE_ALIAS ${name})
endforeach()
set_source_files_properties(qml/Errands.qml qml/FileFacts.qml qml/TrashCan.qml PROPERTIES QT_QML_SINGLETON_TYPE TRUE)

qt_add_library(orla_files SHARED)
qt_add_qml_module(orla_files
    URI Orla.Files
    VERSION 1.0
    DEPENDENCIES QtQuick
    IMPORTS Orla Orla.Services Orla.Settings
    IMPORT_PATH ${QT_QML_OUTPUT_DIRECTORY}
    SOURCES
        file_choice.cpp file_choice.h
        file_clipboard.cpp file_clipboard.h
        file_drag.cpp file_drag.h
        file_entry.cpp file_entry.h
        file_filter.cpp file_filter.h
        file_list.cpp file_list.h
        file_manager.cpp file_manager.h
        file_opener.cpp file_opener.h
        file_operations.cpp file_operations.h
        file_preferences.cpp file_preferences.h
        file_questions.cpp file_questions.h
        file_search.cpp file_search.h
        file_texts.cpp file_texts.h
        file_walk.cpp file_walk.h
        folder_model.cpp folder_model.h
        folder_search.cpp folder_search.h
        folder_size.cpp folder_size.h
        name_widths.cpp name_widths.h
        own_wallpapers.cpp own_wallpapers.h
        picture_file.cpp picture_file.h
        places.cpp places.h
        thumbnails.cpp thumbnails.h
    QML_FILES ${parts}
)
target_include_directories(orla_files PUBLIC ${CMAKE_CURRENT_SOURCE_DIR})
target_link_libraries(orla_files
    PUBLIC KF6::CoreAddons KF6::KIOCore Qt6::Gui Qt6::Qml Qt6::Quick orla_settings
    PRIVATE KF6::Service Qt6::Concurrent orla_launcher orla_picture_answer orla_services
)
add_dependencies(orla_files orla_ui orla_servicesplugin orla_settingsplugin)
orla_shared_module(orla_files orla_filesplugin Orla/Files)
