# The media of Orla (spec 0034). Everything but main.cpp is in a library, for the tests.
file(GLOB pages RELATIVE ${CMAKE_CURRENT_SOURCE_DIR} CONFIGURE_DEPENDS qml/*.qml)
foreach(page IN LISTS pages)
    cmake_path(GET page FILENAME name)
    set_source_files_properties(${page} PROPERTIES QT_RESOURCE_ALIAS ${name})
endforeach()

qt_add_library(orla_player_ui STATIC)
# The windows of Orla.FilesApp are not in the list, because then every start would load them.
qt_add_qml_module(orla_player_ui
    URI Orla.PlayerApp
    VERSION 1.0
    DEPENDENCIES QtQuick
    IMPORTS Orla Orla.App Orla.Files Orla.Services Orla.Settings QtMultimedia
    IMPORT_PATH ${QT_QML_OUTPUT_DIRECTORY}
    SOURCES
        decoder.cpp decoder.h
        library.cpp library.h
        mpris.cpp mpris.h
        play_order.cpp play_order.h
        player.cpp player.h
        spectrum.cpp spectrum.h
        track.cpp track.h
    QML_FILES ${pages}
)
qt_add_shaders(orla_player_ui orla_player_shaders PREFIX /qt/qml/Orla/PlayerApp
    FILES shaders/round_top.frag shaders/waves.frag)
target_include_directories(orla_player_ui PUBLIC ${CMAKE_CURRENT_SOURCE_DIR})
target_link_libraries(orla_player_ui
    PUBLIC KF6::CoreAddons Qt6::DBus Qt6::Multimedia Qt6::Quick orla_files orla_services orla_settings
    PRIVATE Qt6::Concurrent TagLib::tag
)
add_dependencies(orla_player_ui orla_ui orla_files_ui orla_filesplugin orla_servicesplugin orla_settingsplugin)

qt_add_executable(orla_player_app main.cpp)
target_link_libraries(orla_player_app PRIVATE
    orla_app orla_appplugin orla_files orla_files_ui orla_files_uiplugin orla_player_ui orla_player_uiplugin
    orla_surfacesplugin)
orla_application(orla_player_app Player)
