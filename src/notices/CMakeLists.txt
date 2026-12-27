# How the notices look, for the shell and for their application (spec 0028). What they are is in src/services.
file(GLOB parts RELATIVE ${CMAKE_CURRENT_SOURCE_DIR} CONFIGURE_DEPENDS qml/*.qml)
# Beside the C++ types of the module, so that they see each other without an import.
foreach(part IN LISTS parts)
    cmake_path(GET part FILENAME name)
    set_source_files_properties(${part} PROPERTIES QT_RESOURCE_ALIAS ${name})
endforeach()
set_source_files_properties(qml/NoticeActions.qml PROPERTIES QT_QML_SINGLETON_TYPE TRUE)

qt_add_library(orla_notices SHARED)
qt_add_qml_module(orla_notices
    URI Orla.Notices
    VERSION 1.0
    DEPENDENCIES QtQuick
    IMPORTS Orla Orla.Services
    IMPORT_PATH ${QT_QML_OUTPUT_DIRECTORY}
    SOURCES
        notice_pictures.cpp notice_pictures.h
        sent_pictures.cpp sent_pictures.h
    QML_FILES ${parts}
)
target_include_directories(orla_notices PUBLIC ${CMAKE_CURRENT_SOURCE_DIR})
target_link_libraries(orla_notices
    PUBLIC Qt6::DBus Qt6::Gui Qt6::Qml Qt6::Quick
    PRIVATE orla_picture_answer orla_services
)
add_dependencies(orla_notices orla_ui orla_servicesplugin)
orla_shared_module(orla_notices orla_noticesplugin Orla/Notices)
