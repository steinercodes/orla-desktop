# The stored preferences, for C++ and QML, and what shows them in more than one program.

file(GLOB wallpapers CONFIGURE_DEPENDS ${PROJECT_SOURCE_DIR}/design/img/*-[dl].jpg)
foreach(path IN LISTS wallpapers)
    get_filename_component(name ${path} NAME)
    set_source_files_properties(${path} PROPERTIES QT_RESOURCE_ALIAS wallpapers/${name})
endforeach()
set_source_files_properties(StyleNames.qml Wallpapers.qml PROPERTIES QT_QML_SINGLETON_TYPE TRUE)

qt_add_library(orla_settings SHARED)
qt_add_qml_module(orla_settings
    URI Orla.Settings
    VERSION 1.0
    DEPENDENCIES QtQuick
    IMPORTS Orla
    IMPORT_PATH ${QT_QML_OUTPUT_DIRECTORY}
    SOURCES
        appearance.cpp appearance.h
        appearance_settings.cpp appearance_settings.h
        clock.cpp clock.h
        compositor_config.cpp compositor_config.h
        desktop.cpp desktop.h
        own_wallpaper.cpp own_wallpaper.h
        desktop_settings.cpp desktop_settings.h
        item_model.h
        own_files.cpp own_files.h
        stored_values.cpp stored_values.h
        style_catalog.cpp style_catalog.h
        style_miniature.cpp style_miniature.h
        styles.cpp styles.h
        theme_hours.cpp theme_hours.h
        time_zone.cpp time_zone.h
        time_zone_for_qml.cpp
        wall_timer.cpp wall_timer.h
    QML_FILES
        AppearanceFollower.qml
        StyleCard.qml
        StyleMiniature.qml
        StyleNames.qml
        ThemeCards.qml
        Wallpaper.qml
        WallpaperCard.qml
        Wallpapers.qml
    RESOURCES ${wallpapers}
)
target_include_directories(orla_settings PUBLIC ${CMAKE_CURRENT_SOURCE_DIR})
target_link_libraries(orla_settings PUBLIC KF6::ConfigCore Qt6::Gui Qt6::Qml PRIVATE Qt6::DBus Qt6::Quick)
add_dependencies(orla_settings orla_ui)
orla_shared_module(orla_settings orla_settingsplugin Orla/Settings)
