# The frame of windows. KWin loads it, so it needs neither QML nor the rest of the shell.

# Geometry, colors and shadow, and the preferences they follow.
set(frame_sources
    frame_colors.cpp frame_colors.h
    frame_layout.cpp frame_layout.h
    frame_preferences.cpp frame_preferences.h
    frame_shadow.cpp frame_shadow.h
    shared_shadows.cpp shared_shadows.h
    ../settings/appearance.cpp ../settings/appearance.h
    ../settings/desktop.cpp ../settings/desktop.h
    ../settings/own_wallpaper.cpp ../settings/own_wallpaper.h
    ../settings/stored_values.cpp ../settings/stored_values.h
    ../settings/theme_hours.cpp ../settings/theme_hours.h
    ../settings/time_zone.cpp ../settings/time_zone.h
    ../settings/wall_timer.cpp ../settings/wall_timer.h
)
# Drawn inside of the compositor, so it must be fast in debug builds too.
set_source_files_properties(frame_shadow.cpp PROPERTIES COMPILE_OPTIONS -O2)

add_library(orla_decoration MODULE
    ${frame_sources}
    fade.h
    frame_button.cpp frame_button.h
    frame_decoration.cpp frame_decoration.h
    frame_plugin.cpp
)
# KWin looks for decorations in this directory of each plugin path, by the name of the file.
orla_kwin_plugin(orla_decoration org.kde.kdecoration3 org.orla.decoration)
qt_add_resources(orla_decoration orla_decoration_fonts
    PREFIX /orla/fonts
    BASE ${PROJECT_SOURCE_DIR}/qml/Orla/fonts
    FILES
        ${PROJECT_SOURCE_DIR}/qml/Orla/fonts/JetBrainsMono.ttf
        ${PROJECT_SOURCE_DIR}/qml/Orla/fonts/Onest.ttf
)
target_include_directories(orla_decoration PRIVATE ../settings)
target_link_libraries(orla_decoration PRIVATE
    KDecoration3::KDecoration
    KF6::ConfigCore
    KF6::CoreAddons
    KF6::WindowSystem
    Qt6::DBus
    Qt6::QmlIntegration
)

# For the tests.
qt_add_library(orla_frame STATIC EXCLUDE_FROM_ALL ${frame_sources})
target_include_directories(orla_frame PUBLIC ${CMAKE_CURRENT_SOURCE_DIR} ../settings)
target_link_libraries(orla_frame PUBLIC KDecoration3::KDecoration KF6::ConfigCore Qt6::DBus Qt6::Gui Qt6::QmlIntegration)
